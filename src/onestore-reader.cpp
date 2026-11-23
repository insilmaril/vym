#include "onestore-reader.h"

#include <QDebug>
#include <QFile>
#include <QSet>
#include <QtEndian>

using namespace OneStore;

namespace {

// Parse errors are thrown internally and converted to an error string in
// Reader::loadData(). They never leave this file.
struct ParseError {
    QString message;
};

[[noreturn]] void fail(const QString &message) { throw ParseError{message}; }

QString hex(quint64 v) { return QString("0x%1").arg(v, 0, 16); }

const quint64 fileNodeListHeaderMagic = 0xA4567AB1F5F7F4C4ull;
const quint64 fileNodeListFooterMagic = 0x8BC215C38233BA4Bull;
const QUuid guidFileFormat("{109ADD3F-911B-49F5-A5D0-1791EDC8AED8}");
const QUuid guidFileDataStoreObjectHeader("{BDE316E7-2665-4511-A4C4-8D4D0B7A9EAC}");

// FileNode IDs ([MS-ONESTORE] 2.4.3)
enum FileNodeId : quint32 {
    ObjectSpaceManifestRootFND = 0x004,
    ObjectSpaceManifestListReferenceFND = 0x008,
    ObjectSpaceManifestListStartFND = 0x00C,
    RevisionManifestListReferenceFND = 0x010,
    RevisionManifestListStartFND = 0x014,
    RevisionManifestStart4FND = 0x01B,
    RevisionManifestEndFND = 0x01C,
    RevisionManifestStart6FND = 0x01E,
    RevisionManifestStart7FND = 0x01F,
    GlobalIdTableStartFNDX = 0x021,
    GlobalIdTableStart2FND = 0x022,
    GlobalIdTableEntryFNDX = 0x024,
    GlobalIdTableEntry2FNDX = 0x025,
    GlobalIdTableEntry3FNDX = 0x026,
    GlobalIdTableEndFNDX = 0x028,
    ObjectDeclarationWithRefCountFNDX = 0x02D,
    ObjectDeclarationWithRefCount2FNDX = 0x02E,
    ObjectRevisionWithRefCountFNDX = 0x041,
    ObjectRevisionWithRefCount2FNDX = 0x042,
    RootObjectReference2FNDX = 0x059,
    RootObjectReference3FND = 0x05A,
    RevisionRoleDeclarationFND = 0x05C,
    RevisionRoleAndContextDeclarationFND = 0x05D,
    ObjectDeclarationFileData3RefCountFND = 0x072,
    ObjectDeclarationFileData3LargeRefCountFND = 0x073,
    ObjectDataEncryptionKeyV2FNDX = 0x07C,
    ObjectInfoDependencyOverridesFND = 0x084,
    DataSignatureGroupDefinitionFND = 0x08C,
    FileDataStoreListReferenceFND = 0x090,
    FileDataStoreObjectReferenceFND = 0x094,
    ObjectDeclaration2RefCountFND = 0x0A4,
    ObjectDeclaration2LargeRefCountFND = 0x0A5,
    ObjectGroupListReferenceFND = 0x0B0,
    ObjectGroupStartFND = 0x0B4,
    ObjectGroupEndFND = 0x0B8,
    ReadOnlyObjectDeclaration2RefCountFND = 0x0C4,
    ReadOnlyObjectDeclaration2LargeRefCountFND = 0x0C5,
    ChunkTerminatorFND = 0x0FF
};

struct ChunkRef {
    quint64 stp = 0;
    quint64 cb = 0;
    bool isNil() const { return stp == 0xFFFFFFFFFFFFFFFFull; }
    bool isZero() const { return stp == 0 && cb == 0; }
};

/*! Bounds checked little endian reader on a part of the file */
class Stream {
  public:
    Stream() {}
    Stream(const QByteArray *data, quint64 offset, quint64 size)
        : d(data), pos(offset), end(offset + size)
    {
        if (end < offset || end > quint64(data->size()))
            fail(QString("Reference %1 (size %2) points beyond end of file")
                     .arg(hex(offset))
                     .arg(size));
    }

    quint64 position() const { return pos; }
    quint64 remaining() const { return end - pos; }

    quint8 u8() { return quint8(*ptr(1)); }
    quint16 u16() { return qFromLittleEndian<quint16>(ptr(2)); }
    quint32 u32() { return qFromLittleEndian<quint32>(ptr(4)); }
    quint64 u64() { return qFromLittleEndian<quint64>(ptr(8)); }

    QUuid guid()
    {
        // GUIDs are stored in the Microsoft mixed endian layout
        quint32 l = u32();
        quint16 w1 = u16();
        quint16 w2 = u16();
        const uchar *b = reinterpret_cast<const uchar *>(ptr(8));
        return QUuid(l, w1, w2, b[0], b[1], b[2], b[3], b[4], b[5], b[6],
                     b[7]);
    }

    ExtendedGuid extendedGuid()
    {
        ExtendedGuid eg;
        eg.guid = guid();
        eg.n = u32();
        return eg;
    }

    QByteArray bytes(quint64 n)
    {
        const char *p = ptr(n);
        return QByteArray(p, qsizetype(n));
    }

    QString stringInStorageBuffer()
    {
        // [MS-ONESTORE] 2.2.3: number of characters followed by UTF-16
        quint32 cch = u32();
        QByteArray ba = bytes(quint64(cch) * 2);
        return QString::fromUtf16(
            reinterpret_cast<const char16_t *>(ba.constData()), cch);
    }

    ChunkRef chunkRef64x32()
    {
        ChunkRef r;
        r.stp = u64();
        r.cb = u32();
        return r;
    }

  private:
    const char *ptr(quint64 n)
    {
        if (!d || n > end - pos)
            fail(QString("Read beyond end of structure at %1").arg(hex(pos)));
        const char *p = d->constData() + pos;
        pos += n;
        return p;
    }

    const QByteArray *d = nullptr;
    quint64 pos = 0;
    quint64 end = 0;
};

struct FileNode {
    quint32 id = 0;
    quint32 size = 0;
    quint8 stpFormat = 0;
    quint8 cbFormat = 0;
    quint8 baseType = 0;
    quint64 offset = 0;
    ChunkRef ref;  // Only if baseType is 1 or 2
    Stream body;   // Positioned after ref
};

typedef QHash<quint32, QUuid> GlobalIdTable;

struct Revision {
    ExtendedGuid rid;
    ExtendedGuid ridDependent;
    QHash<ExtendedGuid, Object> objects;
    QHash<quint32, ExtendedGuid> roots;
    GlobalIdTable globalIds;
};

struct RoleAssignment {
    ExtendedGuid rid;
    quint32 role;
    ExtendedGuid context;
};

ExtendedGuid resolveCompactId(quint32 cid, const GlobalIdTable &table)
{
    quint32 index = cid >> 8;
    auto it = table.constFind(index);
    if (it == table.constEnd()) {
        if (cid == 0)
            return ExtendedGuid();
        fail(QString("CompactID %1 refers to unknown global ID index %2")
                 .arg(hex(cid))
                 .arg(index));
    }
    ExtendedGuid eg;
    eg.guid = it.value();
    eg.n = cid & 0xFF;
    return eg;
}

struct IdStreams {
    QList<ExtendedGuid> lists[3]; // OIDs, OSIDs, ContextIDs
    int next[3] = {0, 0, 0};

    ExtendedGuid take(int stream)
    {
        if (next[stream] >= lists[stream].size())
            fail("Property refers to more IDs than available in object");
        return lists[stream].at(next[stream]++);
    }
};

} // namespace

///////////////////////////////////////////////////////////////////////

QString ExtendedGuid::toString() const
{
    return QString("%1/%2").arg(guid.toString(QUuid::WithoutBraces)).arg(n);
}

const PropertyValue *PropertySet::value(quint32 id) const
{
    for (const Property &p : properties)
        if (p.id == id)
            return &p.value;
    return nullptr;
}

quint64 PropertySet::scalar(quint32 id, quint64 defaultValue) const
{
    const PropertyValue *v = value(id);
    return v ? v->scalar : defaultValue;
}

QByteArray PropertySet::data(quint32 id) const
{
    const PropertyValue *v = value(id);
    return v ? v->data : QByteArray();
}

QList<ExtendedGuid> PropertySet::ids(quint32 id) const
{
    const PropertyValue *v = value(id);
    return v ? v->ids : QList<ExtendedGuid>();
}

QString PropertySet::string(quint32 id) const
{
    QByteArray ba = data(id);
    QString s = QString::fromUtf16(
        reinterpret_cast<const char16_t *>(ba.constData()), ba.size() / 2);
    while (s.endsWith(QChar(0)))
        s.chop(1);
    return s;
}

///////////////////////////////////////////////////////////////////////

struct Reader::Private {
    QByteArray data;
    QString error;
    QUuid fileType;
    ExtendedGuid rootGosid;
    QHash<quint32, quint32> listNodeCounts; // FileNodeListID -> committed nodes
    QHash<ExtendedGuid, ObjectSpace> spaces;
    QList<ExtendedGuid> spaceOrder;
    QHash<QUuid, ChunkRef> fileDataStore; // guidReference -> FileDataStoreObject

    void readHeader(ChunkRef &transactionLog, ChunkRef &rootList);
    void readTransactionLog(ChunkRef fcr, quint32 transactions);
    QList<FileNode> readFileNodeList(ChunkRef fcr);
    ChunkRef readFileNodeChunkRef(Stream &s, quint8 stpFormat,
                                  quint8 cbFormat);
    void readRootList(ChunkRef fcr);
    void readFileDataStoreList(ChunkRef fcr);
    ObjectSpace readObjectSpace(const ExtendedGuid &gosid, ChunkRef fcr);
    int readGlobalIdTable(const QList<FileNode> &nodes, int i,
                          GlobalIdTable &table, const GlobalIdTable &base);
    void readObjectGroup(ChunkRef fcr, Revision &rev);
    Object readObject(ChunkRef fcr, quint32 jcid, const GlobalIdTable &table);
    PropertySet readPropertySet(Stream &s, IdStreams &ids);
};

void Reader::Private::readHeader(ChunkRef &transactionLog, ChunkRef &rootList)
{
    if (data.size() < 1024)
        fail("File is too small for a OneNote file header");

    Stream s(&data, 0, 1024);
    fileType = s.guid();
    s.guid(); // guidFile
    s.guid(); // guidLegacyFileVersion
    if (s.guid() != guidFileFormat)
        fail("Unknown file format GUID, not a OneNote revision store file");

    Stream t(&data, 96, 4);
    quint32 transactions = t.u32();

    Stream f(&data, 160, 24);
    transactionLog = f.chunkRef64x32();
    rootList = f.chunkRef64x32();

    readTransactionLog(transactionLog, transactions);
}

void Reader::Private::readTransactionLog(ChunkRef fcr, quint32 transactions)
{
    // The transaction log defines, how many FileNodes of each
    // FileNodeList are committed. Later transactions override earlier ones.
    quint32 done = 0;
    QSet<quint64> visited;
    while (done < transactions) {
        if (fcr.isNil() || fcr.isZero() || fcr.cb < 12 ||
            visited.contains(fcr.stp))
            fail("Transaction log is incomplete");
        visited.insert(fcr.stp);

        Stream s(&data, fcr.stp, fcr.cb);
        quint64 entries = (fcr.cb - 12) / 8;
        for (quint64 i = 0; i < entries && done < transactions; i++) {
            quint32 srcId = s.u32();
            quint32 switchValue = s.u32();
            if (srcId == 1) // Sentinel: end of transaction
                done++;
            else if (srcId != 0)
                listNodeCounts[srcId] = switchValue;
        }
        if (done >= transactions)
            break;
        Stream next(&data, fcr.stp + fcr.cb - 12, 12);
        fcr = next.chunkRef64x32();
    }
}

ChunkRef Reader::Private::readFileNodeChunkRef(Stream &s, quint8 stpFormat,
                                               quint8 cbFormat)
{
    ChunkRef r;
    switch (stpFormat) {
    case 0:
        r.stp = s.u64();
        break;
    case 1:
        r.stp = s.u32();
        break;
    case 2:
        r.stp = quint64(s.u16()) * 8;
        break;
    default:
        r.stp = quint64(s.u32()) * 8;
    }
    switch (cbFormat) {
    case 0:
        r.cb = s.u32();
        break;
    case 1:
        r.cb = s.u64();
        break;
    case 2:
        r.cb = quint64(s.u8()) * 8;
        break;
    default:
        r.cb = quint64(s.u16()) * 8;
    }
    // Uncompressed nil references have all bits set
    if ((stpFormat == 1 && r.stp == 0xFFFFFFFFull) ||
        (stpFormat == 2 && r.stp == 0xFFFFull * 8) ||
        (stpFormat == 3 && r.stp == 0xFFFFFFFFull * 8))
        r.stp = 0xFFFFFFFFFFFFFFFFull;
    return r;
}

QList<FileNode> Reader::Private::readFileNodeList(ChunkRef fcr)
{
    QList<FileNode> nodes;
    bool first = true;
    quint32 listId = 0;
    quint32 sequence = 0;
    bool hasCount = false;
    quint32 count = 0;
    QSet<quint64> visited;

    while (true) {
        if (fcr.isNil() || fcr.isZero() || fcr.cb < 36 ||
            visited.contains(fcr.stp))
            fail(QString("Invalid FileNodeList fragment reference %1")
                     .arg(hex(fcr.stp)));
        visited.insert(fcr.stp);

        Stream s(&data, fcr.stp, fcr.cb);
        if (s.u64() != fileNodeListHeaderMagic)
            fail(QString("Invalid FileNodeList header at %1").arg(hex(fcr.stp)));
        quint32 id = s.u32();
        quint32 seq = s.u32();
        if (first) {
            listId = id;
            hasCount = listNodeCounts.contains(listId);
            count = listNodeCounts.value(listId);
            first = false;
        }
        else if (id != listId || seq != sequence)
            fail(QString("FileNodeList fragment out of sequence at %1")
                     .arg(hex(fcr.stp)));
        sequence++;

        quint64 nodesEnd = fcr.stp + fcr.cb - 20;
        while (s.position() + 4 <= nodesEnd &&
               (!hasCount || quint32(nodes.size()) < count)) {
            quint64 offset = s.position();
            Stream peek(&data, offset, 4);
            quint32 header = peek.u32();
            quint32 nodeId = header & 0x3FF;
            if (nodeId == ChunkTerminatorFND || nodeId == 0)
                break; // Continue in next fragment
            FileNode n;
            n.id = nodeId;
            n.size = (header >> 10) & 0x1FFF;
            n.stpFormat = (header >> 23) & 0x3;
            n.cbFormat = (header >> 25) & 0x3;
            n.baseType = (header >> 27) & 0xF;
            n.offset = offset;
            if (n.size < 4 || offset + n.size > nodesEnd)
                fail(QString("Invalid size of FileNode %1 at %2")
                         .arg(hex(nodeId), hex(offset)));
            n.body = Stream(&data, offset + 4, n.size - 4);
            if (n.baseType == 1 || n.baseType == 2)
                n.ref = readFileNodeChunkRef(n.body, n.stpFormat, n.cbFormat);
            nodes.append(n);
            s = Stream(&data, offset + n.size, nodesEnd - offset - n.size + 20);
        }

        Stream tail(&data, fcr.stp + fcr.cb - 20, 20);
        ChunkRef next = tail.chunkRef64x32();
        if (tail.u64() != fileNodeListFooterMagic)
            fail(QString("Invalid FileNodeList footer at %1").arg(hex(fcr.stp)));

        if (hasCount && quint32(nodes.size()) >= count)
            break;
        if (next.isNil() || next.isZero())
            break;
        fcr = next;
    }
    return nodes;
}

void Reader::Private::readRootList(ChunkRef fcr)
{
    for (FileNode &n : readFileNodeList(fcr)) {
        switch (n.id) {
        case ObjectSpaceManifestRootFND:
            rootGosid = n.body.extendedGuid();
            break;
        case ObjectSpaceManifestListReferenceFND: {
            ExtendedGuid gosid = n.body.extendedGuid();
            spaces.insert(gosid, readObjectSpace(gosid, n.ref));
            spaceOrder.append(gosid);
            break;
        }
        case FileDataStoreListReferenceFND:
            readFileDataStoreList(n.ref);
            break;
        default:
            fail(QString("Unknown FileNode %1 in root file node list")
                     .arg(hex(n.id)));
        }
    }
    if (rootGosid.isNil())
        fail("No root object space found");
}

void Reader::Private::readFileDataStoreList(ChunkRef fcr)
{
    for (FileNode &n : readFileNodeList(fcr)) {
        if (n.id != FileDataStoreObjectReferenceFND)
            fail(QString("Unknown FileNode %1 in file data store list")
                     .arg(hex(n.id)));
        fileDataStore.insert(n.body.guid(), n.ref);
    }
}

int Reader::Private::readGlobalIdTable(const QList<FileNode> &nodes, int i,
                                       GlobalIdTable &table,
                                       const GlobalIdTable &base)
{
    table.clear();
    for (i++; i < nodes.size(); i++) {
        FileNode n = nodes.at(i);
        switch (n.id) {
        case GlobalIdTableEntryFNDX: {
            quint32 index = n.body.u32();
            table[index] = n.body.guid();
            break;
        }
        case GlobalIdTableEntry2FNDX: {
            quint32 from = n.body.u32();
            quint32 to = n.body.u32();
            if (!base.contains(from))
                fail("Global ID table refers to unknown index");
            table[to] = base.value(from);
            break;
        }
        case GlobalIdTableEntry3FNDX: {
            quint32 fromStart = n.body.u32();
            quint32 count = n.body.u32();
            quint32 toStart = n.body.u32();
            for (quint32 k = 0; k < count; k++) {
                if (!base.contains(fromStart + k))
                    fail("Global ID table refers to unknown index");
                table[toStart + k] = base.value(fromStart + k);
            }
            break;
        }
        case GlobalIdTableEndFNDX:
            return i + 1;
        default:
            fail(QString("Unknown FileNode %1 in global ID table")
                     .arg(hex(n.id)));
        }
    }
    fail("Global ID table without end");
}

ObjectSpace Reader::Private::readObjectSpace(const ExtendedGuid &gosid,
                                             ChunkRef fcr)
{
    // Object space manifest list: use the last revision manifest list
    ChunkRef revisionList;
    bool found = false;
    for (FileNode &n : readFileNodeList(fcr)) {
        if (n.id == RevisionManifestListReferenceFND) {
            revisionList = n.ref;
            found = true;
        }
        else if (n.id != ObjectSpaceManifestListStartFND)
            fail(QString("Unknown FileNode %1 in object space manifest list")
                     .arg(hex(n.id)));
    }
    if (!found)
        fail("Object space without revision manifest list");

    QList<FileNode> nodes = readFileNodeList(revisionList);
    QHash<ExtendedGuid, Revision> revisions;
    QList<RoleAssignment> roles;

    int i = 0;
    while (i < nodes.size()) {
        FileNode n = nodes.at(i);
        switch (n.id) {
        case RevisionManifestListStartFND:
            i++;
            break;
        case RevisionManifestStart4FND:
        case RevisionManifestStart6FND:
        case RevisionManifestStart7FND: {
            Revision rev;
            RoleAssignment ra;
            rev.rid = n.body.extendedGuid();
            rev.ridDependent = n.body.extendedGuid();
            if (n.id == RevisionManifestStart4FND)
                n.body.u64(); // timeCreation
            ra.role = n.body.u32();
            n.body.u16(); // odcsDefault
            if (n.id == RevisionManifestStart7FND)
                ra.context = n.body.extendedGuid();
            ra.rid = rev.rid;

            const GlobalIdTable baseTable =
                revisions.value(rev.ridDependent).globalIds;

            for (i++; i < nodes.size() && nodes.at(i).id != RevisionManifestEndFND;) {
                FileNode m = nodes.at(i);
                switch (m.id) {
                case ObjectGroupListReferenceFND:
                    readObjectGroup(m.ref, rev);
                    i++;
                    break;
                case GlobalIdTableStartFNDX:
                case GlobalIdTableStart2FND:
                    i = readGlobalIdTable(nodes, i, rev.globalIds, baseTable);
                    break;
                case RootObjectReference3FND: {
                    ExtendedGuid oid = m.body.extendedGuid();
                    rev.roots[m.body.u32()] = oid;
                    i++;
                    break;
                }
                case RootObjectReference2FNDX: {
                    ExtendedGuid oid =
                        resolveCompactId(m.body.u32(), rev.globalIds);
                    rev.roots[m.body.u32()] = oid;
                    i++;
                    break;
                }
                case ObjectDeclarationWithRefCountFNDX:
                case ObjectDeclarationWithRefCount2FNDX: {
                    ExtendedGuid oid =
                        resolveCompactId(m.body.u32(), rev.globalIds);
                    quint32 jci = m.body.u16() & 0x3FF;
                    rev.objects[oid] =
                        readObject(m.ref, jci | 0x00020000, rev.globalIds);
                    i++;
                    break;
                }
                case ObjectRevisionWithRefCountFNDX:
                case ObjectRevisionWithRefCount2FNDX: {
                    // JCID is taken from earlier declaration when merging
                    ExtendedGuid oid =
                        resolveCompactId(m.body.u32(), rev.globalIds);
                    rev.objects[oid] = readObject(m.ref, 0, rev.globalIds);
                    i++;
                    break;
                }
                case ObjectInfoDependencyOverridesFND:
                case DataSignatureGroupDefinitionFND:
                    i++;
                    break;
                case ObjectDataEncryptionKeyV2FNDX:
                    fail("Encrypted (password protected) sections are not "
                         "supported");
                default:
                    fail(QString("Unknown FileNode %1 in revision manifest at %2")
                             .arg(hex(m.id), hex(m.offset)));
                }
            }
            if (i >= nodes.size())
                fail("Revision manifest without end");
            i++; // RevisionManifestEndFND
            revisions.insert(rev.rid, rev);
            roles.append(ra);
            break;
        }
        case RevisionRoleDeclarationFND: {
            RoleAssignment ra;
            ra.rid = n.body.extendedGuid();
            ra.role = n.body.u32();
            roles.append(ra);
            i++;
            break;
        }
        case RevisionRoleAndContextDeclarationFND: {
            RoleAssignment ra;
            ra.rid = n.body.extendedGuid();
            ra.role = n.body.u32();
            ra.context = n.body.extendedGuid();
            roles.append(ra);
            i++;
            break;
        }
        case ObjectDataEncryptionKeyV2FNDX:
            fail("Encrypted (password protected) sections are not supported");
        default:
            fail(QString("Unknown FileNode %1 in revision manifest list at %2")
                     .arg(hex(n.id), hex(n.offset)));
        }
    }

    // Current revision: latest one with default role and default context
    ExtendedGuid current;
    for (const RoleAssignment &ra : roles)
        if (ra.role == 1 && ra.context.isNil())
            current = ra.rid;

    ObjectSpace space;
    space.gosid = gosid;
    if (current.isNil())
        return space; // No content

    // Collect chain of dependent revisions, oldest first
    QList<const Revision *> chain;
    QSet<ExtendedGuid> seen;
    ExtendedGuid rid = current;
    while (!rid.isNil()) {
        if (seen.contains(rid))
            fail("Cyclic revision dependency");
        seen.insert(rid);
        auto it = revisions.constFind(rid);
        if (it == revisions.constEnd())
            fail(QString("Unknown revision %1").arg(rid.toString()));
        chain.prepend(&it.value());
        rid = it.value().ridDependent;
    }

    for (const Revision *rev : chain) {
        for (auto it = rev->objects.constBegin(); it != rev->objects.constEnd();
             ++it) {
            Object o = it.value();
            if (o.jcid == 0) {
                if (!space.objects.contains(it.key()))
                    fail("Revised object without declaration");
                o.jcid = space.objects.value(it.key()).jcid;
            }
            space.objects.insert(it.key(), o);
        }
        for (auto it = rev->roots.constBegin(); it != rev->roots.constEnd(); ++it)
            space.roots.insert(it.key(), it.value());
    }
    return space;
}

void Reader::Private::readObjectGroup(ChunkRef fcr, Revision &rev)
{
    QList<FileNode> nodes = readFileNodeList(fcr);
    GlobalIdTable table;
    int i = 0;
    while (i < nodes.size()) {
        FileNode n = nodes.at(i);
        switch (n.id) {
        case ObjectGroupStartFND:
        case ObjectGroupEndFND:
        case DataSignatureGroupDefinitionFND:
            i++;
            break;
        case GlobalIdTableStartFNDX:
        case GlobalIdTableStart2FND:
            i = readGlobalIdTable(nodes, i, table, GlobalIdTable());
            break;
        case ObjectDeclaration2RefCountFND:
        case ObjectDeclaration2LargeRefCountFND:
        case ReadOnlyObjectDeclaration2RefCountFND:
        case ReadOnlyObjectDeclaration2LargeRefCountFND: {
            ExtendedGuid oid = resolveCompactId(n.body.u32(), table);
            quint32 jcid = n.body.u32();
            rev.objects[oid] = readObject(n.ref, jcid, table);
            i++;
            break;
        }
        case ObjectDeclarationFileData3RefCountFND:
        case ObjectDeclarationFileData3LargeRefCountFND: {
            // Images and embedded files
            ExtendedGuid oid = resolveCompactId(n.body.u32(), table);
            Object o;
            o.jcid = n.body.u32();
            o.isFileData = true;
            if (n.id == ObjectDeclarationFileData3RefCountFND)
                n.body.u8(); // cRef
            else
                n.body.u32();
            o.fileDataReference = n.body.stringInStorageBuffer();
            o.fileExtension = n.body.stringInStorageBuffer();
            rev.objects[oid] = o;
            i++;
            break;
        }
        default:
            fail(QString("Unknown FileNode %1 in object group at %2")
                     .arg(hex(n.id), hex(n.offset)));
        }
    }
}

Object Reader::Private::readObject(ChunkRef fcr, quint32 jcid,
                                   const GlobalIdTable &table)
{
    // ObjectSpaceObjectPropSet ([MS-ONESTORE] 2.6.1)
    Stream s(&data, fcr.stp, fcr.cb);
    IdStreams ids;

    auto readIds = [&](int stream) -> quint32 {
        quint32 header = s.u32();
        quint32 count = header & 0xFFFFFF;
        for (quint32 k = 0; k < count; k++)
            ids.lists[stream].append(resolveCompactId(s.u32(), table));
        return header;
    };

    quint32 oidHeader = readIds(0);
    if (!(oidHeader & 0x80000000)) { // OsidStreamNotPresent
        quint32 osidHeader = readIds(1);
        if (osidHeader & 0x40000000) // ExtendedStreamsPresent
            readIds(2);
    }

    Object o;
    o.jcid = jcid;
    o.props = readPropertySet(s, ids);
    return o;
}

PropertySet Reader::Private::readPropertySet(Stream &s, IdStreams &ids)
{
    PropertySet ps;
    quint16 count = s.u16();
    QList<quint32> prids;
    for (quint16 k = 0; k < count; k++)
        prids.append(s.u32());

    for (quint32 prid : prids) {
        Property p;
        p.id = prid & 0x7FFFFFFF;
        p.value.type = PropertyType((prid >> 26) & 0x1F);
        PropertyValue &v = p.value;
        switch (v.type) {
        case PropNoData:
            break;
        case PropBool:
            v.scalar = prid >> 31;
            break;
        case PropOneByte:
            v.scalar = s.u8();
            break;
        case PropTwoBytes:
            v.scalar = s.u16();
            break;
        case PropFourBytes:
            v.scalar = s.u32();
            break;
        case PropEightBytes:
            v.scalar = s.u64();
            break;
        case PropFourBytesOfLengthFollowedByData:
            v.data = s.bytes(s.u32());
            break;
        case PropObjectId:
            v.ids.append(ids.take(0));
            break;
        case PropObjectSpaceId:
            v.ids.append(ids.take(1));
            break;
        case PropContextId:
            v.ids.append(ids.take(2));
            break;
        case PropArrayOfObjectIds:
        case PropArrayOfObjectSpaceIds:
        case PropArrayOfContextIds: {
            int stream = v.type == PropArrayOfObjectIds        ? 0
                         : v.type == PropArrayOfObjectSpaceIds ? 1
                                                               : 2;
            quint32 n = s.u32();
            for (quint32 k = 0; k < n; k++)
                v.ids.append(ids.take(stream));
            break;
        }
        case PropArrayOfPropertyValues: {
            quint32 n = s.u32();
            if (n > 0) {
                s.u32(); // prid of the property sets
                for (quint32 k = 0; k < n; k++)
                    v.sets.push_back(readPropertySet(s, ids));
            }
            break;
        }
        case PropPropertySet:
            v.sets.push_back(readPropertySet(s, ids));
            break;
        default:
            fail(QString("Unknown property type %1 in property %2")
                     .arg(hex(v.type), hex(prid)));
        }
        ps.properties.push_back(std::move(p));
    }
    return ps;
}

///////////////////////////////////////////////////////////////////////

Reader::Reader() : d(new Private) {}

Reader::~Reader() { delete d; }

bool Reader::load(const QString &path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        d->error = QString("Could not open %1: %2").arg(path, file.errorString());
        return false;
    }
    return loadData(file.readAll());
}

bool Reader::loadData(const QByteArray &data)
{
    d->data = data;
    d->error.clear();
    d->spaces.clear();
    d->spaceOrder.clear();
    d->listNodeCounts.clear();
    d->rootGosid = ExtendedGuid();
    d->fileDataStore.clear();

    try {
        ChunkRef transactionLog, rootList;
        d->readHeader(transactionLog, rootList);
        d->readRootList(rootList);
    }
    catch (const ParseError &e) {
        d->error = e.message;
        d->spaces.clear();
        return false;
    }
    return true;
}

QString Reader::errorString() const { return d->error; }

QUuid Reader::fileType() const { return d->fileType; }

bool Reader::isSection() const { return d->fileType == guidFileTypeSection; }

bool Reader::isToc() const { return d->fileType == guidFileTypeToc; }

ExtendedGuid Reader::rootObjectSpaceId() const { return d->rootGosid; }

const ObjectSpace *Reader::objectSpace(const ExtendedGuid &gosid) const
{
    auto it = d->spaces.constFind(gosid);
    return it == d->spaces.constEnd() ? nullptr : &it.value();
}

const Object *Reader::object(const ExtendedGuid &gosid,
                             const ExtendedGuid &oid) const
{
    const ObjectSpace *space = objectSpace(gosid);
    if (!space)
        return nullptr;
    auto it = space->objects.constFind(oid);
    return it == space->objects.constEnd() ? nullptr : &it.value();
}

const Object *Reader::rootObject(const ExtendedGuid &gosid, quint32 role) const
{
    const ObjectSpace *space = objectSpace(gosid);
    if (!space || !space->roots.contains(role))
        return nullptr;
    return object(gosid, space->roots.value(role));
}

QByteArray Reader::fileData(const Object *o) const
{
    if (!o || !o->isFileData)
        return QByteArray();

    // References to the file data store look like "<ifndf>{GUID}".
    // Other references ("<file>" for files in a onefiles folder,
    // "<invfdo>" for invalid objects) are not supported.
    const QString prefix("<ifndf>");
    if (!o->fileDataReference.startsWith(prefix)) {
        qWarning() << "OneStore::Reader: Unsupported file data reference"
                   << o->fileDataReference;
        return QByteArray();
    }
    QUuid guid(QStringView(o->fileDataReference).mid(prefix.length()));
    auto it = d->fileDataStore.constFind(guid);
    if (it == d->fileDataStore.constEnd()) {
        qWarning() << "OneStore::Reader: Missing file data"
                   << o->fileDataReference;
        return QByteArray();
    }

    try {
        // [MS-ONESTORE] 2.6.13 FileDataStoreObject
        Stream s(&d->data, it.value().stp, it.value().cb);
        if (s.guid() != guidFileDataStoreObjectHeader)
            fail("Invalid FileDataStoreObject header");
        quint64 cb = s.u64();
        s.u32(); // unused
        s.u64(); // reserved
        return s.bytes(cb);
    }
    catch (const ParseError &e) {
        qWarning() << "OneStore::Reader:" << e.message;
        return QByteArray();
    }
}

namespace {
QString dumpPropertySet(const PropertySet &ps, const QString &indent)
{
    QString s;
    for (const Property &p : ps.properties) {
        const PropertyValue &v = p.value;
        QString val;
        switch (v.type) {
        case PropFourBytesOfLengthFollowedByData:
            if (v.data.size() >= 2 && v.data.size() % 2 == 0 && v.data.at(1) == 0)
                val = "\"" +
                      QString::fromUtf16(
                          reinterpret_cast<const char16_t *>(v.data.constData()),
                          v.data.size() / 2) +
                      "\"";
            else
                val = "0x" + v.data.left(32).toHex();
            break;
        case PropObjectId:
        case PropObjectSpaceId:
        case PropContextId:
        case PropArrayOfObjectIds:
        case PropArrayOfObjectSpaceIds:
        case PropArrayOfContextIds: {
            QStringList l;
            for (const ExtendedGuid &eg : v.ids)
                l << eg.toString();
            val = "[" + l.join(", ") + "]";
            break;
        }
        case PropNoData:
        case PropArrayOfPropertyValues:
        case PropPropertySet:
            break;
        default:
            val = QString::number(v.scalar);
        }
        s += QString("%1%2 = %3\n").arg(indent, hex(p.id), val);
        for (const PropertySet &sub : v.sets)
            s += dumpPropertySet(sub, indent + "    ");
    }
    return s;
}
} // namespace

QString Reader::dump() const
{
    QString s = QString("File type %1, root object space %2\n")
                    .arg(d->fileType.toString(), d->rootGosid.toString());
    for (const ExtendedGuid &gosid : d->spaceOrder) {
        const ObjectSpace &space = d->spaces[gosid];
        s += QString("Object space %1\n").arg(gosid.toString());
        for (auto it = space.roots.constBegin(); it != space.roots.constEnd(); ++it)
            s += QString("  Root role %1: %2\n")
                     .arg(it.key())
                     .arg(it.value().toString());
        for (auto it = space.objects.constBegin();
             it != space.objects.constEnd(); ++it) {
            s += QString("  Object %1 jcid=%2%3\n")
                     .arg(it.key().toString(), hex(it.value().jcid),
                          it.value().isFileData
                              ? QString(" (file data %1 %2)")
                                    .arg(it.value().fileDataReference,
                                         it.value().fileExtension)
                              : QString());
            s += dumpPropertySet(it.value().props, "    ");
        }
    }
    return s;
}
