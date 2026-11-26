#include "imports.h"

#include "attributeitem.h"
#include "branchitem.h"
#include "imageitem.h"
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
#include <QStringDecoder>
#include <QTextDocumentFragment>
#include <QtEndian>

#include <algorithm>
#include <cstring>

extern Main *mainWindow;
extern QDir vymBaseDir;
extern QDir tmpVymDir;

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
    // Create inside tmpVymDir, so that removeDir() cleans up later
    tmpDir.setPath(makeTmpDir(ok, tmpVymDir.path(), "vym-import"));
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

QString jcidName(quint32 jcid)
{
    return QString("0x%1").arg(jcid, 8, 16, QChar('0'));
}

// Windows-1252 characters 0x80-0x9F, which differ from Latin-1
const char16_t cp1252High[32] = {
    0x20AC, 0x0081, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
    0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x008D, 0x017D, 0x008F,
    0x0090, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
    0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x009D, 0x017E, 0x0178};

// Code page of TextExtendedAscii depends on language ID (LCID) of text
int codePageForLanguage(quint32 lcid)
{
    switch (lcid & 0x3FF) { // Primary language
    case 0x05: case 0x0E: case 0x15: case 0x18: case 0x1A: case 0x1B:
    case 0x1C: case 0x24:
        return 1250; // Central European
    case 0x02: case 0x19: case 0x22: case 0x23: case 0x2F:
        return 1251; // Cyrillic
    case 0x08:
        return 1253; // Greek
    case 0x1F:
        return 1254; // Turkish
    case 0x0D:
        return 1255; // Hebrew
    case 0x01: case 0x20: case 0x29:
        return 1256; // Arabic
    case 0x25: case 0x26: case 0x27:
        return 1257; // Baltic
    case 0x2A:
        return 1258; // Vietnamese
    case 0x1E:
        return 874; // Thai
    default:
        return 1252; // Western
    }
}

QString decodeExtendedAscii(const QByteArray &ba, quint32 lcid)
{
    int codePage = codePageForLanguage(lcid);
    if (codePage != 1252) {
        QStringDecoder decoder(QString("windows-%1").arg(codePage).toLatin1());
        if (decoder.isValid())
            return decoder.decode(ba);
        qWarning() << "ImportOneNote: Code page" << codePage
                   << "not available, using Windows-1252";
    }

    QString s;
    s.reserve(ba.size());
    for (char c : ba) {
        uchar u = uchar(c);
        s += (u >= 0x80 && u < 0xA0) ? QChar(cp1252High[u - 0x80]) : QChar(u);
    }
    return s;
}

QString cssColor(quint64 colorRef)
{
    // COLORREF is 0x00bbggrr
    return QColor(colorRef & 0xFF, (colorRef >> 8) & 0xFF,
                  (colorRef >> 16) & 0xFF)
        .name();
}

// CSS for formatting of a paragraph style or text run
QString styleCss(const PropertySet &ps, bool withFont)
{
    QStringList css;
    if (ps.has(Bold) && ps.scalar(Bold))
        css << "font-weight:600";
    if (ps.has(Italic) && ps.scalar(Italic))
        css << "font-style:italic";

    QStringList decoration;
    if (ps.has(Underline) && ps.scalar(Underline))
        decoration << "underline";
    if (ps.has(Strikethrough) && ps.scalar(Strikethrough))
        decoration << "line-through";
    if (!decoration.isEmpty())
        css << "text-decoration:" + decoration.join(" ");

    if (ps.has(Superscript) && ps.scalar(Superscript))
        css << "vertical-align:super";
    else if (ps.has(Subscript) && ps.scalar(Subscript))
        css << "vertical-align:sub";

    if (withFont) {
        if (ps.has(Font))
            css << QString("font-family:'%1'").arg(ps.string(Font));
        if (ps.has(FontSize))
            css << QString("font-size:%1pt").arg(ps.scalar(FontSize) / 2.0);
    }
    // Black is treated like automatic color, as OneNote does in dark mode.
    // Otherwise text would not be readable on dark note backgrounds.
    if (ps.has(FontColor) && ps.scalar(FontColor) != colorRefAuto &&
        (ps.scalar(FontColor) & 0xFFFFFF) != 0)
        css << "color:" + cssColor(ps.scalar(FontColor));
    if (ps.has(Highlight) && ps.scalar(Highlight) != colorRefAuto)
        css << "background-color:" + cssColor(ps.scalar(Highlight));

    return css.join("; ");
}

QString withStyle(const QString &html, const QString &css)
{
    if (css.isEmpty() || html.isEmpty())
        return html;
    return QString("<span style=\"%1\">%2</span>").arg(css, html);
}

} // namespace

/*! Collects HTML blocks (paragraphs, lists, tables) of a note. Consecutive
    list items with the same format are merged into one list.  */
class ImportOneNote::HtmlWriter {
  public:
    void block(const QString &html, bool empty = false)
    {
        closeList();
        blocks.append(html);
        emptyBlocks.append(empty);
    }

    void listItem(const QString &key, const QString &openTag,
                  const QString &tag, const QString &itemHtml)
    {
        if (key != openKey) {
            closeList();
            blocks.append(openTag);
            emptyBlocks.append(false);
            openKey = key;
            closeTag = QString("</%1>").arg(tag);
        }
        blocks.last() += "<li>" + itemHtml + "</li>";
    }

    QString finish()
    {
        closeList();
        // Remove empty paragraphs at beginning and end
        while (!blocks.isEmpty() && emptyBlocks.first()) {
            blocks.removeFirst();
            emptyBlocks.removeFirst();
        }
        while (!blocks.isEmpty() && emptyBlocks.last()) {
            blocks.removeLast();
            emptyBlocks.removeLast();
        }
        return blocks.join("\n");
    }

    bool isEmpty() const { return blocks.isEmpty(); }

  private:
    void closeList()
    {
        if (!closeTag.isEmpty())
            blocks.last() += closeTag;
        openKey.clear();
        closeTag.clear();
    }

    QStringList blocks;
    QList<bool> emptyBlocks;
    QString openKey;
    QString closeTag;
};

BranchItem *ImportOneNote::addBranch(BranchItem *parent, const QString &heading)
{
    BranchItem *bi = model->addNewBranch(parent);
    if (!bi)
        errorStringInt = QObject::tr("Could not create branch");
    else
        model->setHeadingPlainText(heading, bi);
    return bi;
}

bool ImportOneNote::unknownElement(quint32 jcid, const QString &context)
{
    errorStringInt = QObject::tr("Unknown element %1 in %2")
                         .arg(jcidName(jcid), context);
    return false;
}

void ImportOneNote::unsupportedElement(quint32 jcid)
{
    // Warn only once per element type and page
    QString key = jcidName(jcid) + context;
    if (warnedElements.contains(key))
        return;
    warnedElements.insert(key);
    qWarning() << "ImportOneNote: Skipping unsupported element"
               << jcidName(jcid) << "in" << context;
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
        QString name = entry->props.string(FolderChildFilename);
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

    QString sectionName = QFileInfo(path).fileName();
    context = sectionName;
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
                title = meta->props.string(CachedTitleString).trimmed();
                level = meta->props.scalar(PageLevel, 1);
            }

            context = sectionName + " / " + (title.isEmpty() ? "?" : title);
            QList<Content> outlines;
            QList<Image> pageImages;
            if (!readPage(reader, pages.at(k), outlines, pageImages))
                return false;

            if (title.isEmpty() && outlines.isEmpty() && pageImages.isEmpty()) {
                qDebug() << "ImportOneNote: Skipping empty page in"
                         << sectionName;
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
                addContent(pageBranch, outlines.first());
            else
                for (int n = 0; n < outlines.size(); n++) {
                    const Content &c = outlines.at(n);
                    QString heading;
                    for (const QString &line : c.plainText.split('\n')) {
                        heading = line.trimmed();
                        if (!heading.isEmpty())
                            break;
                    }
                    if (heading.isEmpty())
                        heading = QObject::tr("Content %1", "OneNote import")
                                      .arg(n + 1);
                    if (heading.length() > 50)
                        heading = heading.left(49) + QChar(0x2026);
                    BranchItem *bi = addBranch(pageBranch, heading);
                    if (!bi)
                        return false;
                    addContent(bi, c);
                }

            // Images placed directly on page
            for (const Image &img : pageImages)
                addImage(pageBranch, img);
        }
    }

    return true;
}

const Object *ImportOneNote::object(const ExtendedGuid &oid)
{
    return currentReader ? currentReader->object(currentSpace, oid) : nullptr;
}

bool ImportOneNote::readPage(const Reader &reader, const ExtendedGuid &gosid,
                             QList<Content> &outlines,
                             QList<Image> &pageImages)
{
    currentReader = &reader;
    currentSpace = gosid;

    const Object *manifest = reader.rootObject(gosid, RootRoleDefaultContent);
    if (!manifest)
        return true; // Page without content
    if (manifest->jcid != jcidPageManifestNode)
        return unknownElement(manifest->jcid, context);

    for (const ExtendedGuid &pageId : manifest->props.ids(ContentChildNodes)) {
        const Object *page = object(pageId);
        if (!page)
            continue;
        if (page->jcid != jcidPageNode)
            return unknownElement(page->jcid, context);

        // Title (StructureElementChildNodes) is already known from metadata
        for (const ExtendedGuid &id : page->props.ids(ElementChildNodes)) {
            const Object *element = object(id);
            if (!element)
                continue;
            switch (element->jcid) {
            case jcidOutlineNode: {
                Content c;
                HtmlWriter writer;
                ListCounters counters;
                if (!renderElements(element->props.ids(ElementChildNodes), 0,
                                    c, writer, counters))
                    return false;
                c.html = writer.finish();
                c.plainText =
                    QTextDocumentFragment::fromHtml(c.html).toPlainText();
                if (!c.plainText.trimmed().isEmpty() || !c.images.isEmpty())
                    outlines << c;
                break;
            }
            case jcidImageNode:
                pageImages << readImage(*element);
                break;
            case jcidEmbeddedFileNode:
            case jcidInkContainer:
                unsupportedElement(element->jcid);
                break;
            default:
                return unknownElement(element->jcid, context);
            }
        }
    }
    return true;
}

bool ImportOneNote::renderElements(const QList<ExtendedGuid> &ids, int depth,
                                   Content &c, HtmlWriter &writer,
                                   ListCounters &counters)
{
    for (const ExtendedGuid &id : ids) {
        const Object *oe = object(id);
        if (!oe)
            continue;

        if (oe->jcid == jcidOutlineGroup) {
            // Group adds an extra indentation level
            if (!renderElements(oe->props.ids(ElementChildNodes), depth + 1, c,
                                writer, counters))
                return false;
            continue;
        }
        if (oe->jcid != jcidOutlineElementNode)
            return unknownElement(oe->jcid, context);

        // Numbering of deeper levels starts again
        for (int d : counters.keys())
            if (d > depth)
                counters.remove(d);

        QString contentHtml;
        bool isBlock = false;
        for (const ExtendedGuid &cid : oe->props.ids(ContentChildNodes)) {
            const Object *content = object(cid);
            if (!content)
                continue;
            switch (content->jcid) {
            case jcidRichTextOENode:
                contentHtml += richTextHtml(content->props);
                break;
            case jcidTableNode: {
                QString table;
                if (!tableHtml(*content, c, table))
                    return false;
                contentHtml += table;
                isBlock = true;
                break;
            }
            case jcidImageNode: {
                Image img = readImage(*content);
                c.images << img;
                // Placeholder keeps position of image in text
                contentHtml +=
                    QString("[%1: %2]")
                        .arg(QObject::tr("Image", "OneNote import"),
                             img.name.toHtmlEscaped());
                break;
            }
            case jcidEmbeddedFileNode:
            case jcidInkContainer:
                unsupportedElement(content->jcid);
                break;
            default:
                return unknownElement(content->jcid, context);
            }
        }

        ListFormat list = listFormat(*oe);
        if (list.isList) {
            QString key = QString("%1|%2").arg(depth).arg(list.key);
            QString css = QString("margin-top:0px; margin-bottom:0px; "
                                  "-qt-list-indent:%1; list-style-type:%2;")
                              .arg(qMax(1, depth))
                              .arg(list.cssType);
            QString openTag;
            if (list.numbered) {
                // Automatic numbering continues for same format on same level
                int n = 1;
                if (list.restart >= 0)
                    n = list.restart;
                else if (counters.contains(depth) &&
                         counters.value(depth).first == list.key)
                    n = counters.value(depth).second;
                counters[depth] = qMakePair(list.key, n + 1);
                if (list.restart >= 0)
                    key += QString("|restart%1").arg(n);

                if (!list.prefix.isEmpty())
                    css += QString(" -qt-list-number-prefix:%1;").arg(list.prefix);
                if (list.suffix != ".")
                    css += QString(" -qt-list-number-suffix:%1;").arg(list.suffix);
                openTag = QString("<ol start=\"%1\" style=\"%2\">").arg(n).arg(css);
            }
            else
                openTag = QString("<ul style=\"%1\">").arg(css);

            writer.listItem(key, openTag, list.numbered ? "ol" : "ul",
                            contentHtml.isEmpty() ? "<br />" : contentHtml);
        }
        else if (isBlock)
            writer.block(contentHtml);
        else {
            // Empty paragraphs need -qt-paragraph-type, otherwise Qt
            // renders the <br /> as two lines
            bool empty = contentHtml.isEmpty();
            writer.block(QString("<p style=\"%1margin-top:0px; margin-bottom:0px; "
                                 "-qt-block-indent:%2; white-space:pre-wrap;\">"
                                 "%3</p>")
                             .arg(empty ? "-qt-paragraph-type:empty; " : "")
                             .arg(depth)
                             .arg(empty ? "<br />" : contentHtml),
                         empty);
        }

        if (!renderElements(oe->props.ids(ElementChildNodes), depth + 1, c,
                            writer, counters))
            return false;
    }
    return true;
}

ImportOneNote::ListFormat ImportOneNote::listFormat(const Object &oe)
{
    ListFormat list;
    QList<ExtendedGuid> ids = oe.props.ids(ListNodes);
    if (ids.isEmpty())
        return list;

    list.isList = true;
    list.cssType = "disc";
    list.key = "ul";

    const Object *node = object(ids.first());
    if (!node || node->jcid != jcidNumberListNode)
        return list;

    // [MS-ONE] 2.3.20: First character is the length of the format string
    QByteArray raw = node->props.data(NumberListFormat);
    QString s = QString::fromUtf16(
        reinterpret_cast<const char16_t *>(raw.constData()), raw.size() / 2);
    QString format = s.isEmpty() ? QString() : s.mid(1, s.at(0).unicode());

    int i = format.indexOf(QChar(0xFFFD));
    if (i >= 0 && i + 1 < format.size()) {
        list.numbered = true;
        list.key = "ol" + format;
        switch (format.at(i + 1).unicode()) { // MSONFC values
        case 1:
            list.cssType = "upper-roman";
            break;
        case 2:
            list.cssType = "lower-roman";
            break;
        case 3:
            list.cssType = "upper-alpha";
            break;
        case 4:
            list.cssType = "lower-alpha";
            break;
        default:
            list.cssType = "decimal";
        }
        list.prefix = format.left(i);
        list.suffix = format.mid(i + 2);
        // Characters, which would break the CSS
        static const QRegularExpression invalid("[;\"'<>&]");
        list.prefix.remove(invalid);
        list.suffix.remove(invalid);
        if (node->props.has(ListRestart))
            list.restart = node->props.scalar(ListRestart);
    }
    else {
        QString glyph = format.trimmed();
        QString font = node->props.string(ListFont);
        list.key = "ul" + glyph + font;
        if (glyph == QString(QChar(0x25CB)) || glyph == "o" ||
            glyph == QString(QChar(0x25E6)))
            list.cssType = "circle";
        else if (glyph == QString(QChar(0x25AA)) ||
                 glyph == QString(QChar(0x25A0)) ||
                 (font == "Wingdings" && glyph == QString(QChar(0xA7))))
            list.cssType = "square";
    }
    return list;
}

QString ImportOneNote::richTextHtml(const PropertySet &ps)
{
    QString text;
    if (ps.has(RichEditTextUnicode))
        text = ps.string(RichEditTextUnicode);
    else
        text = decodeExtendedAscii(ps.data(TextExtendedAscii),
                                   ps.scalar(RichEditTextLangID, 0));
    while (text.endsWith(QChar(0)))
        text.chop(1);

    // Formatting of whole paragraph. Font of normal paragraphs ("p") is
    // not used, so that the default font of vym notes applies.
    QString paragraphCss;
    QList<ExtendedGuid> styleIds = ps.ids(ParagraphStyle);
    if (!styleIds.isEmpty())
        if (const Object *style = object(styleIds.first())) {
            QString styleId = style->props.string(ParagraphStyleId);
            paragraphCss = styleCss(style->props,
                                    !styleId.isEmpty() && styleId != "p");
        }

    // Text runs: TextRunIndex has the end positions of all runs but the last
    QList<int> ends;
    QByteArray indexData = ps.data(TextRunIndex);
    for (int i = 0; i + 4 <= indexData.size(); i += 4)
        ends << int(qFromLittleEndian<quint32>(indexData.constData() + i));
    QList<ExtendedGuid> formats = ps.ids(TextRunFormatting);

    QString html;
    int start = 0;
    for (int r = 0; r <= ends.size(); r++) {
        int end = r < ends.size() ? qBound(start, ends.at(r), int(text.size()))
                                  : int(text.size());
        QString run = text.mid(start, end - start);
        start = end;
        if (r == ends.size())
            // Trailing soft line break
            while (run.endsWith(QChar('\v')))
                run.chop(1);
        if (run.isEmpty())
            continue;

        QString runHtml = run.toHtmlEscaped();
        runHtml.replace(QChar('\v'), "<br />");

        if (r < formats.size())
            if (const Object *format = object(formats.at(r)))
                runHtml = withStyle(runHtml, styleCss(format->props, true));
        html += runHtml;
    }
    return withStyle(html, paragraphCss);
}

bool ImportOneNote::tableHtml(const Object &table, Content &c, QString &html)
{
    bool borders = !table.props.has(TableBordersVisible) ||
                   table.props.scalar(TableBordersVisible);

    // [MS-ONE] 2.2.66: Number of columns, then widths as floats in
    // half-inch increments
    QList<int> widths;
    QByteArray widthData = table.props.data(TableColumnWidths);
    if (!widthData.isEmpty()) {
        int count = uchar(widthData.at(0));
        for (int i = 0; i < count && 1 + 4 * (i + 1) <= widthData.size(); i++) {
            quint32 bits =
                qFromLittleEndian<quint32>(widthData.constData() + 1 + 4 * i);
            float width;
            std::memcpy(&width, &bits, sizeof(width));
            widths << qRound(width * 48); // 96 dpi
        }
    }

    html = QString("<table border=\"%1\" cellspacing=\"0\" cellpadding=\"4\" "
                   "style=\"border-collapse:collapse;\">")
               .arg(borders ? 1 : 0);
    for (const ExtendedGuid &rowId : table.props.ids(ElementChildNodes)) {
        const Object *row = object(rowId);
        if (!row)
            continue;
        if (row->jcid != jcidTableRowNode)
            return unknownElement(row->jcid, context);
        html += "<tr>";
        int column = 0;
        for (const ExtendedGuid &cellId : row->props.ids(ElementChildNodes)) {
            const Object *cell = object(cellId);
            if (!cell)
                continue;
            if (cell->jcid != jcidTableCellNode)
                return unknownElement(cell->jcid, context);
            HtmlWriter cellWriter;
            ListCounters cellCounters;
            if (!renderElements(cell->props.ids(ElementChildNodes), 0, c,
                                cellWriter, cellCounters))
                return false;
            QString width = column < widths.size() && widths.at(column) > 0
                                ? QString(" width=\"%1\"").arg(widths.at(column))
                                : QString();
            html += QString("<td valign=\"top\"%1>%2</td>")
                        .arg(width, cellWriter.finish());
            column++;
        }
        html += "</tr>";
    }
    html += "</table>";
    return true;
}

ImportOneNote::Image ImportOneNote::readImage(const Object &imageNode)
{
    Image img;
    img.name = imageNode.props.string(ImageAltText).trimmed();
    if (img.name.isEmpty())
        img.name = imageNode.props.string(ImageFilename).trimmed();
    if (img.name.isEmpty())
        img.name = QObject::tr("Image", "OneNote import");

    QList<ExtendedGuid> ids = imageNode.props.ids(PictureContainer);
    if (!ids.isEmpty())
        if (const Object *file = object(ids.first())) {
            img.data = currentReader->fileData(file);
            img.extension = file->fileExtension;
        }
    if (img.data.isEmpty())
        qWarning() << "ImportOneNote: No data for image" << img.name << "in"
                   << context;
    return img;
}

void ImportOneNote::addContent(BranchItem *bi, const Content &c)
{
    if (!c.html.isEmpty()) {
        VymNote note;
        note.setRichText("<html><head><meta name=\"qrichtext\" content=\"1\" />"
                         "</head><body>" +
                         c.html + "</body></html>");
        model->setNote(note, bi);
    }
    for (const Image &img : c.images)
        addImage(bi, img);
}

void ImportOneNote::addImage(BranchItem *bi, const Image &img)
{
    if (img.data.isEmpty())
        return;

    QString extension = img.extension.isEmpty() ? ".png" : img.extension;
    if (!extension.startsWith('.'))
        extension.prepend('.');
    QString path = tmpDir.filePath(
        QString("onenote-image-%1%2").arg(++imageCounter).arg(extension));
    QFile file(path);
    if (!file.open(QIODevice::WriteOnly) || file.write(img.data) != img.data.size()) {
        qWarning() << "ImportOneNote: Could not write image" << path;
        return;
    }
    file.close();

    ImageItem *ii = model->loadImage(bi, path);
    if (!ii) {
        qWarning() << "ImportOneNote: Could not load image" << img.name
                   << "in" << context;
        return;
    }
    model->setHeadingPlainText(img.name, ii);
}
