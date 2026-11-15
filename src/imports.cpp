#include "imports.h"

#include "attributeitem.h"
#include "branchitem.h"
#include "file.h"
#include "mainwindow.h"
#include "misc.h"
#include "onestore-reader.h"
#include "vymmodel.h"
#include "vymnote.h"
#include "xsltproc.h"
#include "zip-agent.h"

#include <QMessageBox>
#include <QProcess>
#include <QStandardPaths>

#include <algorithm>

extern Main *mainWindow;
extern QDir vymBaseDir;

ImportBase::ImportBase()
{
    model = nullptr;
    init();
}

ImportBase::ImportBase(VymModel *m)
{
    model = m;
    init();
}

ImportBase::~ImportBase()
{
    // Remove tmpdir
    removeDir(tmpDir);
}

void ImportBase::init()
{
    bool ok;
    tmpDir.setPath(makeTmpDir(ok, "vym-import"));
    if (!tmpDir.exists() || !ok)
        QMessageBox::critical(
            0, QObject::tr("Error"),
            QObject::tr("Couldn't access temporary directory\n"));
}

void ImportBase::setDir(const QString &p) { inputDir = p; }

void ImportBase::setFile(const QString &p) { inputFile = p; }

bool ImportBase::transform() { return true; }

QString ImportBase::getTransformedFile() { return transformedFile; }

/////////////////////////////////////////////////
ImportFirefoxBookmarks::ImportFirefoxBookmarks(VymModel *m) : ImportBase(m) 
{
    totalBookmarks = currentBookmarks = 0;
}

bool ImportFirefoxBookmarks::transform()
{
    QStringList lines;
    QFile file(inputFile);

    progressDialog.setAutoReset(false);
    progressDialog.setAutoClose(false);
    progressDialog.setMinimumWidth(600);
    progressDialog.setCancelButton(nullptr);
    progressDialog.setWindowTitle(QObject::tr("Import Firefox bookmarks","Import dialog"));
    progressDialog.setLabelText(
        QObject::tr("Loading bookmarks:", "Progress dialog while importing bookmarks"));

    if (file.open(QIODevice::ReadOnly)) {
        QJsonDocument jsdoc = QJsonDocument::fromJson(file.readAll());
        file.close();

        QJsonObject jsobj = jsdoc.object();

        QJsonArray jsarr = jsobj["children"].toArray();
        for (auto value : jsarr) {
            // For modifications also forwarding references with "auto && v" could be used
            parseJson (value, ParseMode::countBookmarks);
        }

        progressDialog.setRange(0, totalBookmarks);
        progressDialog.setValue(1);
        progressDialog.setWindowModality(Qt::WindowModal);
        progressDialog.show();
        QApplication::processEvents();

        model->blockReposition();

        parseJson (jsobj, ParseMode::buildMap);
        
        model->unblockReposition();

        mainWindow->statusMessage(
                QObject::tr("Imported %1 bookmarks", "Import dialog").arg(totalBookmarks));
    }

    return false;
}

//FIXME-4 Check importing Firefox bookmarks. Switch from JSON to HTML?
//        Or include lz4 to decompress FF json bookmarks?
//        https://unix.stackexchange.com/questions/326897/how-to-decompress-jsonlz4-files-firefox-bookmark-backups-using-the-command-lin
//        HTML is not valid XML :-(

bool ImportFirefoxBookmarks::parseJson(QJsonValue jsval, ParseMode mode, BranchItem *selbi)
{
    if (!selbi) {
        selbi = model->getSelectedBranch();
        if (!selbi) {
            qWarning() << "ImportFirefoxBookmarks: No branch selected!";
            return false;
        }
    }

    QJsonObject jsobj = jsval.toObject();

    if (mode == countBookmarks) {
        // Count bookmarks 
        if (jsobj.contains("uri") && jsobj["uri"].isString())
            totalBookmarks++;
    } else {
        // Build map
        selbi = model->addNewBranch(selbi);
        selbi->setHeadingPlainText(jsobj["title"].toString());

        if (jsobj.contains("uri") && jsobj["uri"].isString()) {
            currentBookmarks++;
            progressDialog.setValue(currentBookmarks);
            selbi->setUrl(jsobj["uri"].toString());
        }

        foreach (QString key, jsobj.keys())
        {
            QVariant v;
            if (key != "children") {
                // Integer types: dateAdded, id, index, lastModified, typeCode
                // Special: postData
                if (key == "dateAdded" || key == "lastModified") {
                    qlonglong l = jsobj[key].toVariant().toLongLong();
                    QDateTime dt;
                    dt.setMSecsSinceEpoch(l / 1000);
                    v = dt;
                } else if (key == "id" || key == "index" || 
                        key == "lastModified" || key == "typeCode" ) {
                    v = jsobj[key].toInt();
                } else if (key == "postData") 
                    v = QString("null");
                else if (jsobj[key].isString())     // FIXME-5 type checks no longer needed qith QVariant
                    v = jsobj[key].toString();
                else {
                // Ignore only the "postdata: null" field for now
                    qWarning() << "Firefox import, unknown key type: " << jsobj[key].type();
                    qDebug() << "                Firefox bookmark: " << key << jsobj[key].toString();
                    v =QString("unknown type.");
                }

                model->setAttribute(selbi, key, v);
            }
        }

        model->emitDataChanged(selbi); // FIXME-5 required, but can reposition in between be blocked?
    } // build bookmakrs

    if (jsobj.contains("children") && jsobj["children"].isArray()) {

        QJsonArray jsarr = jsobj["children"].toArray();
        for (auto value : jsarr) {
            parseJson (value, mode, selbi);
        }

        if (selbi->depth() > 2) {
            selbi->scroll();
            model->emitDataChanged(selbi); // FIXME-5 required, but can reposition in between be blocked?
        }
    } 

    return true;
}
   
/////////////////////////////////////////////////
bool ImportMM::transform()
{
    // try to unzip
    ZipAgent zipAgent(tmpDir, inputFile);
    zipAgent.setBackgroundProcess(false);
    zipAgent.startUnzip();
    if (zipAgent.exitStatus() == QProcess::NormalExit) {
        // Set short name, too. Search from behind:
        transformedFile = inputFile;
        int i = transformedFile.lastIndexOf("/");
        if (i >= 0)
            transformedFile = transformedFile.remove(0, i + 1);
        transformedFile.replace(".mmap", ".xml");
        transformedFile = tmpDir.path() + "/" + transformedFile;

        XSLTProc p;
        p.setInputFile(tmpDir.path() + "/Document.xml");
        p.setOutputFile(transformedFile);
        p.setXSLFile(vymBaseDir.path() + "/styles/mmap2vym.xsl");
        p.process();

        return true;
    }
    else
        return false;
}

/////////////////////////////////////////////////
ImportOneNote::ImportOneNote(VymModel *m) : ImportBase(m) {}

QString ImportOneNote::errorString() { return errorStringInt; }

bool ImportOneNote::transform()
{
    errorStringInt.clear();

    if (!model) {
        errorStringInt = QObject::tr("No map available for import");
        return false;
    }

    if (!model->select("mc:0")) {
        errorStringInt = QObject::tr("Could not select map center");
        return false;
    }
    BranchItem *center = model->getSelectedBranch();

    QFileInfo fi(inputFile);
    QString suffix = fi.suffix().toLower();
    if (suffix != "onepkg" && suffix != "one") {
        errorStringInt =
            QObject::tr("Unknown file type: %1").arg(fi.fileName());
        return false;
    }

    model->blockReposition();

    // Notebook name (.onepkg) or section name (.one) becomes MapCenter
    model->setHeadingPlainText(fi.completeBaseName(), center);

    bool ok;
    if (suffix == "onepkg") {
        QString unpackPath = tmpDir.path() + "/onepkg";
        ok = unpackPackage(unpackPath) &&
             readNotebookDir(QDir(unpackPath), center);
    }
    else
        ok = readSection(inputFile, center);

    model->unblockReposition();

    if (ok)
        mainWindow->statusMessage(
            QObject::tr("Imported OneNote file %1").arg(fi.fileName()));

    return ok;
}

bool ImportOneNote::unpackPackage(const QString &destPath)
{
    // .onepkg files are Microsoft Cabinet (CAB) archives. Qt cannot read
    // them, so use bsdtar (libarchive) or cabextract.
    // On macOS and Windows 10+ the system tar is bsdtar.
    QString tool;
    QStringList args;

    QString path = QStandardPaths::findExecutable("bsdtar");
    if (!path.isEmpty()) {
        tool = path;
        args << "-xf" << inputFile << "-C" << destPath;
    }
    else {
        path = QStandardPaths::findExecutable("cabextract");
        if (!path.isEmpty()) {
            tool = path;
            args << "-q" << "-d" << destPath << inputFile;
        }
#if defined(Q_OS_WINDOWS) || defined(Q_OS_MACOS)
        else {
            path = QStandardPaths::findExecutable("tar");
            if (!path.isEmpty()) {
                tool = path;
                args << "-xf" << inputFile << "-C" << destPath;
            }
        }
#endif
    }

    if (tool.isEmpty()) {
        errorStringInt = QObject::tr(
            "No tool found to unpack OneNote packages (.onepkg).\n"
            "Please install bsdtar (libarchive) or cabextract.");
        return false;
    }

    if (!QDir().mkpath(destPath)) {
        errorStringInt =
            QObject::tr("Could not create directory %1").arg(destPath);
        return false;
    }

    QProcess proc;
    proc.start(tool, args);
    if (!proc.waitForStarted() || !proc.waitForFinished(60000) ||
        proc.exitStatus() != QProcess::NormalExit || proc.exitCode() != 0) {
        errorStringInt =
            QObject::tr("Could not unpack %1 using %2:\n%3")
                .arg(inputFile, tool,
                     QString::fromLocal8Bit(proc.readAllStandardError()));
        return false;
    }

    return true;
}

namespace {

using namespace OneStore;

// Known OneNote elements, which are not imported yet. They are skipped with
// a warning, while unknown elements cause the import to fail.
bool isKnownUnsupported(quint32 jcid)
{
    switch (jcid) {
    case jcidImageNode:
    case jcidTableNode:
    case jcidEmbeddedFileNode:
    case jcidNumberListNode:
        return true;
    default:
        return false;
    }
}

QString unicodeString(const QByteArray &ba)
{
    QString s = QString::fromUtf16(
        reinterpret_cast<const char16_t *>(ba.constData()), ba.size() / 2);
    while (s.endsWith(QChar(0)))
        s.chop(1);
    return s;
}

QString richTextString(const PropertySet &ps)
{
    QString s;
    if (ps.has(RichEditTextUnicode))
        s = unicodeString(ps.data(RichEditTextUnicode));
    else
        s = QString::fromLatin1(ps.data(TextExtendedAscii));
    while (s.endsWith(QChar(0)))
        s.chop(1);
    // Vertical tab is used for soft line breaks
    s.replace(QChar('\v'), QChar('\n'));
    return s;
}

QString jcidName(quint32 jcid) { return QString("0x%1").arg(jcid, 8, 16, QChar('0')); }

} // namespace

BranchItem *ImportOneNote::addBranch(BranchItem *parent, const QString &heading)
{
    BranchItem *bi = model->addNewBranch(parent);
    if (!bi)
        errorStringInt = QObject::tr("Could not create branch");
    else
        model->setHeadingPlainText(heading, bi);
    return bi;
}

void ImportOneNote::setNoteText(BranchItem *bi, const QString &text)
{
    VymNote note;
    note.setPlainText(text);
    model->setNote(note, bi);
}

bool ImportOneNote::unknownElement(quint32 jcid, const QString &context)
{
    errorStringInt = QObject::tr("Unknown element %1 in %2")
                         .arg(jcidName(jcid), context);
    return false;
}

QStringList ImportOneNote::tocOrder(const QDir &dir)
{
    // Order of sections and section groups is stored in the .onetoc2 file
    QStringList tocFiles =
        dir.entryList(QStringList() << "*.onetoc2", QDir::Files, QDir::Name);
    if (tocFiles.isEmpty())
        return QStringList();

    Reader reader;
    QString path = dir.filePath(tocFiles.first());
    if (!reader.load(path) || !reader.isToc()) {
        qWarning() << "ImportOneNote: Ignoring table of contents" << path
                   << reader.errorString();
        return QStringList();
    }

    ExtendedGuid root = reader.rootObjectSpaceId();
    const Object *toc = reader.rootObject(root);
    if (!toc)
        return QStringList();

    QList<QPair<quint64, QString>> entries;
    for (const ExtendedGuid &oid : toc->props.ids(TocChildren)) {
        const Object *entry = reader.object(root, oid);
        if (!entry || !entry->props.has(FolderChildFilename))
            continue;
        QString name = unicodeString(entry->props.data(FolderChildFilename));
        quint64 order =
            entry->props.scalar(NotebookElementOrderingID, entries.size());
        entries.append(qMakePair(order, name));
    }
    std::stable_sort(entries.begin(), entries.end(),
                     [](const QPair<quint64, QString> &a,
                        const QPair<quint64, QString> &b) {
                         return a.first < b.first;
                     });

    QStringList names;
    for (const auto &e : entries)
        names << e.second;
    return names;
}

bool ImportOneNote::readNotebookDir(const QDir &dir, BranchItem *parent)
{
    QStringList names = tocOrder(dir);

    // Add sections and groups, which are not in the table of contents
    QStringList onDisk =
        dir.entryList(QStringList() << "*.one", QDir::Files, QDir::Name);
    onDisk << dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
    for (const QString &name : onDisk)
        if (!names.contains(name)) {
            if (!names.isEmpty())
                qWarning() << "ImportOneNote: Not in table of contents:"
                           << dir.filePath(name);
            names << name;
        }

    for (const QString &name : names) {
        if (name == "OneNote_RecycleBin")
            continue;

        QFileInfo fi(dir.filePath(name));
        if (!fi.exists()) {
            qWarning() << "ImportOneNote: Missing in notebook:"
                       << fi.filePath();
            continue;
        }

        if (fi.isDir()) {
            // Section group
            BranchItem *bi = addBranch(parent, fi.fileName());
            if (!bi || !readNotebookDir(QDir(fi.filePath()), bi))
                return false;
        }
        else if (fi.suffix().toLower() == "one") {
            // Section
            BranchItem *bi = addBranch(parent, fi.completeBaseName());
            if (!bi || !readSection(fi.filePath(), bi))
                return false;
        }
    }

    return true;
}

bool ImportOneNote::readSection(const QString &path, BranchItem *parent)
{
    Reader reader;
    if (!reader.load(path)) {
        errorStringInt = QString("%1:\n%2").arg(path, reader.errorString());
        return false;
    }
    if (!reader.isSection()) {
        errorStringInt =
            QObject::tr("%1 is not a OneNote section file").arg(path);
        return false;
    }

    QString context = QFileInfo(path).fileName();
    ExtendedGuid root = reader.rootObjectSpaceId();
    const Object *section = reader.rootObject(root);
    if (!section) {
        errorStringInt = QObject::tr("No section found in %1").arg(context);
        return false;
    }
    if (section->jcid != jcidSectionNode)
        return unknownElement(section->jcid, context);

    // Pages are flat lists in page series. Subpages are pages with
    // a higher PageLevel following their parent page.
    for (const ExtendedGuid &seriesId : section->props.ids(ElementChildNodes)) {
        const Object *series = reader.object(root, seriesId);
        if (!series) {
            errorStringInt =
                QObject::tr("Missing page series in %1").arg(context);
            return false;
        }
        if (series->jcid != jcidPageSeriesNode)
            return unknownElement(series->jcid, context);

        QList<ExtendedGuid> pages =
            series->props.ids(ChildGraphSpaceElementNodes);
        QList<QPair<quint64, BranchItem *>> parents;

        for (int k = 0; k < pages.size(); k++) {
            // Use metadata of page itself. The copies in the page series
            // (MetaDataObjectsAboveGraphSpace) are not in the same order.
            const Object *meta =
                reader.rootObject(pages.at(k), RootRoleMetaData);

            QString title;
            quint64 level = 1;
            if (meta && meta->jcid == jcidPageMetaData) {
                title = unicodeString(meta->props.data(CachedTitleString))
                            .trimmed();
                level = meta->props.scalar(PageLevel, 1);
            }

            QStringList outlines;
            if (!readPage(reader, pages.at(k),
                          context + " / " + (title.isEmpty() ? "?" : title),
                          outlines))
                return false;

            if (title.isEmpty() && outlines.isEmpty()) {
                qDebug() << "ImportOneNote: Skipping empty page in" << context;
                continue;
            }
            if (title.isEmpty())
                title = QObject::tr("Untitled Page", "OneNote import");

            while (!parents.isEmpty() && parents.last().first >= level)
                parents.removeLast();
            BranchItem *pageBranch = addBranch(
                parents.isEmpty() ? parent : parents.last().second, title);
            if (!pageBranch)
                return false;
            parents.append(qMakePair(level, pageBranch));

            // One content section becomes note of page, several become
            // child branches with notes
            if (outlines.size() == 1)
                setNoteText(pageBranch, outlines.first());
            else
                for (const QString &text : outlines) {
                    QString heading = text.section('\n', 0, 0).trimmed();
                    if (heading.length() > 50)
                        heading = heading.left(49) + QChar(0x2026);
                    BranchItem *bi = addBranch(pageBranch, heading);
                    if (!bi)
                        return false;
                    setNoteText(bi, text);
                }
        }
    }

    return true;
}

bool ImportOneNote::readPage(const Reader &reader, const ExtendedGuid &gosid,
                             const QString &context, QStringList &outlines)
{
    const Object *manifest = reader.rootObject(gosid, RootRoleDefaultContent);
    if (!manifest)
        return true; // Page without content
    if (manifest->jcid != jcidPageManifestNode)
        return unknownElement(manifest->jcid, context);

    for (const ExtendedGuid &pageId : manifest->props.ids(ContentChildNodes)) {
        const Object *page = reader.object(gosid, pageId);
        if (!page)
            continue;
        if (page->jcid != jcidPageNode)
            return unknownElement(page->jcid, context);

        // Title (StructureElementChildNodes) is already known from metadata
        for (const ExtendedGuid &id : page->props.ids(ElementChildNodes)) {
            const Object *element = reader.object(gosid, id);
            if (!element)
                continue;
            if (element->jcid == jcidOutlineNode) {
                QStringList lines;
                if (!readOutlineElements(reader, gosid,
                                         element->props.ids(ElementChildNodes),
                                         0, context, lines))
                    return false;
                // Remove empty lines at beginning and end
                while (!lines.isEmpty() && lines.first().trimmed().isEmpty())
                    lines.removeFirst();
                while (!lines.isEmpty() && lines.last().trimmed().isEmpty())
                    lines.removeLast();
                if (!lines.isEmpty())
                    outlines << lines.join("\n");
            }
            else if (isKnownUnsupported(element->jcid))
                qWarning() << "ImportOneNote: Skipping unsupported element"
                           << jcidName(element->jcid) << "in" << context;
            else
                return unknownElement(element->jcid, context);
        }
    }
    return true;
}

bool ImportOneNote::readOutlineElements(const Reader &reader,
                                        const ExtendedGuid &gosid,
                                        const QList<ExtendedGuid> &ids,
                                        int depth, const QString &context,
                                        QStringList &lines)
{
    QString indent(depth * 4, QChar(' '));

    for (const ExtendedGuid &id : ids) {
        const Object *oe = reader.object(gosid, id);
        if (!oe)
            continue;

        if (oe->jcid == jcidOutlineGroup) {
            if (!readOutlineElements(reader, gosid,
                                     oe->props.ids(ElementChildNodes), depth,
                                     context, lines))
                return false;
            continue;
        }
        if (oe->jcid != jcidOutlineElementNode)
            return unknownElement(oe->jcid, context);

        // FIXME-3 Numbered lists are imported as bullet lists for now
        QString prefix = oe->props.has(ListNodes) ? QString("%1 ").arg(QChar(0x2022)) : QString();

        for (const ExtendedGuid &cid : oe->props.ids(ContentChildNodes)) {
            const Object *content = reader.object(gosid, cid);
            if (!content)
                continue;
            if (content->jcid == jcidRichTextOENode) {
                QStringList textLines =
                    richTextString(content->props).split('\n');
                for (int k = 0; k < textLines.size(); k++) {
                    QString line = textLines.at(k);
                    if (k == 0)
                        line = indent + prefix + line;
                    else
                        line = indent + QString(prefix.length(), QChar(' ')) + line;
                    lines << (line.trimmed().isEmpty() ? QString() : line);
                }
                // Trailing soft line break
                if (textLines.size() > 1 && textLines.last().isEmpty())
                    lines.removeLast();
            }
            else if (isKnownUnsupported(content->jcid))
                qWarning() << "ImportOneNote: Skipping unsupported element"
                           << jcidName(content->jcid) << "in" << context;
            else
                return unknownElement(content->jcid, context);
        }

        if (!readOutlineElements(reader, gosid,
                                 oe->props.ids(ElementChildNodes), depth + 1,
                                 context, lines))
            return false;
    }
    return true;
}
