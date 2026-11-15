#ifndef ONESTORE_READER_H
#define ONESTORE_READER_H

#include <QByteArray>
#include <QHash>
#include <QList>
#include <QString>
#include <QUuid>

#include <vector>

/*! \brief Low-level reader for the Microsoft OneNote revision store file
    format [MS-ONESTORE], used by .one (section) and .onetoc2 (table of
    contents) files.

    The reader resolves the current revision of each object space and
    provides its objects with their property sets. Interpretation of
    objects and properties ([MS-ONE]) is left to the caller, e.g.
    ImportOneNote.
*/

namespace OneStore {

// File types (guidFileType in header)
const QUuid guidFileTypeSection("{7B5C52E4-D88C-4DA7-AEB1-5378D02996D3}");
const QUuid guidFileTypeToc("{43FF2FA1-EFD9-4C76-9EE2-10EA5722765F}");

// Root roles of objects in a revision
enum RootRole : quint32 {
    RootRoleDefaultContent = 1,
    RootRoleMetaData = 2,
    RootRoleVersionMetaData = 4
};

// [MS-ONE] 2.1.13 JCIDs used by the importer
enum Jcid : quint32 {
    jcidPersistablePropertyContainerForTOC = 0x00020001,
    jcidSectionNode = 0x00060007,
    jcidPageSeriesNode = 0x00060008,
    jcidPageNode = 0x0006000B,
    jcidOutlineNode = 0x0006000C,
    jcidOutlineElementNode = 0x0006000D,
    jcidRichTextOENode = 0x0006000E,
    jcidImageNode = 0x00060011,
    jcidNumberListNode = 0x00060012,
    jcidOutlineGroup = 0x00060019,
    jcidTableNode = 0x00060022,
    jcidTableRowNode = 0x00060023,
    jcidTableCellNode = 0x00060024,
    jcidTitleNode = 0x0006002C,
    jcidPageMetaData = 0x00020030,
    jcidSectionMetaData = 0x00020031,
    jcidEmbeddedFileNode = 0x00060035,
    jcidPageManifestNode = 0x00060037
};

// [MS-ONE] 2.1.12 PropertyIDs used by the importer
enum PropertyId : quint32 {
    ContentChildNodes = 0x24001C1F,
    ElementChildNodes = 0x24001C20,
    RichEditTextUnicode = 0x1C001C22,
    ListNodes = 0x24001C26,
    NotebookElementOrderingID = 0x14001CB9,
    CachedTitleString = 0x1C001CF3,
    TocChildren = 0x24001CF6,
    StructureElementChildNodes = 0x24001D5F,
    ChildGraphSpaceElementNodes = 0x2C001D63,
    FolderChildFilename = 0x1C001D6B,
    PageLevel = 0x14001DFF,
    TextExtendedAscii = 0x1C003498
};

// [MS-ONESTORE] 2.6.6 PropertyID types
enum PropertyType : quint8 {
    PropNoData = 0x1,
    PropBool = 0x2,
    PropOneByte = 0x3,
    PropTwoBytes = 0x4,
    PropFourBytes = 0x5,
    PropEightBytes = 0x6,
    PropFourBytesOfLengthFollowedByData = 0x7,
    PropObjectId = 0x8,
    PropArrayOfObjectIds = 0x9,
    PropObjectSpaceId = 0xA,
    PropArrayOfObjectSpaceIds = 0xB,
    PropContextId = 0xC,
    PropArrayOfContextIds = 0xD,
    PropArrayOfPropertyValues = 0x10,
    PropPropertySet = 0x11
};

struct ExtendedGuid {
    QUuid guid;
    quint32 n = 0;

    bool isNil() const { return guid.isNull() && n == 0; }
    bool operator==(const ExtendedGuid &o) const
    {
        return guid == o.guid && n == o.n;
    }
    bool operator!=(const ExtendedGuid &o) const { return !(*this == o); }
    QString toString() const;
};

inline size_t qHash(const ExtendedGuid &eg, size_t seed = 0)
{
    return ::qHash(eg.guid, seed) ^ eg.n;
}

struct PropertySet;

struct PropertyValue {
    PropertyType type = PropNoData;
    quint64 scalar = 0;          // Bool and 1/2/4/8 byte values
    QByteArray data;             // FourBytesOfLengthFollowedByData
    QList<ExtendedGuid> ids;     // Object, object space and context IDs
    std::vector<PropertySet> sets; // PropertySet and ArrayOfPropertyValues
};

struct Property {
    quint32 id; // PropertyID without boolValue bit, including type
    PropertyValue value;
};

struct PropertySet {
    std::vector<Property> properties;

    const PropertyValue *value(quint32 id) const;
    bool has(quint32 id) const { return value(id) != nullptr; }
    quint64 scalar(quint32 id, quint64 defaultValue = 0) const;
    QByteArray data(quint32 id) const;
    QList<ExtendedGuid> ids(quint32 id) const;
};

struct Object {
    quint32 jcid = 0;
    bool isFileData = false;
    PropertySet props;
};

/*! Current state of one object space (all objects of the current revision,
    including objects inherited from dependent revisions). */
struct ObjectSpace {
    ExtendedGuid gosid;
    QHash<ExtendedGuid, Object> objects;
    QHash<quint32, ExtendedGuid> roots; // RootRole -> object ID
};

class Reader {
  public:
    Reader();

    bool load(const QString &path);
    bool loadData(const QByteArray &data);
    QString errorString() const;

    QUuid fileType() const;
    bool isSection() const;
    bool isToc() const;

    ExtendedGuid rootObjectSpaceId() const;
    const ObjectSpace *objectSpace(const ExtendedGuid &gosid) const;
    const Object *object(const ExtendedGuid &gosid,
                         const ExtendedGuid &oid) const;
    const Object *rootObject(const ExtendedGuid &gosid,
                             quint32 role = RootRoleDefaultContent) const;

    QString dump() const; //! For debugging

  private:
    struct Private;
    Private *d;

  public:
    ~Reader();
    Reader(const Reader &) = delete;
    Reader &operator=(const Reader &) = delete;
};

} // namespace OneStore

#endif
