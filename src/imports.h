#ifndef IMPORTS_H
#define IMPORTS_H

#include <iostream>
#include <QDir>
#include <QProgressDialog>
#include <QSet>
#include <QString>

#include "onestore-reader.h"
#include "settings.h"

class VymModel;
class BranchItem;


///////////////////////////////////////////////////////////////////////

class ImportBase {
  public:
    ImportBase();
    ImportBase(VymModel *m);
    virtual ~ImportBase();
    void init();
    virtual void setDir(const QString &);
    virtual void setFile(const QString &);
    virtual bool transform();
    virtual QString getTransformedFile();

  protected:
    VymModel *model;
    QDir tmpDir;
    QString inputDir;
    QString inputFile;
    QString transformedFile;
};

///////////////////////////////////////////////////////////////////////
class ImportFirefoxBookmarks : public ImportBase {
  public:
    enum ParseMode {countBookmarks, buildMap};
    ImportFirefoxBookmarks(VymModel *m);
    bool transform();
  private:
    QProgressDialog progressDialog;
    bool parseJson(QJsonValue jsval, ParseMode mode, BranchItem *selbi = nullptr);  

    uint totalBookmarks;
    uint currentBookmarks;
};

///////////////////////////////////////////////////////////////////////
class ImportMM : public ImportBase {
  public:
    bool transform();
};

///////////////////////////////////////////////////////////////////////
class ImportOneNote : public ImportBase {
  public:
    ImportOneNote(VymModel *m);
    bool transform();
    QString errorString();

  private:
    class HtmlWriter;

    struct Image {
        QString name;
        QByteArray data;
        QString extension;
    };

    //! Content section (outline) of a page
    struct Content {
        QString html;
        QString plainText;
        QList<Image> images;
    };

    struct ListFormat {
        bool isList = false;
        bool numbered = false;
        QString cssType;
        QString prefix;
        QString suffix;
        qint64 restart = -1;
        QString key; //! Identifies list items with same format
    };

    //! Depth -> (format key, next number) for numbered lists
    typedef QHash<int, QPair<QString, int>> ListCounters;

    bool unpackPackage(const QString &destPath);
    QStringList tocOrder(const QDir &dir);
    bool readNotebookDir(const QDir &dir, BranchItem *parent);
    bool readSection(const QString &path, BranchItem *parent);
    bool readPage(const OneStore::Reader &reader,
                  const OneStore::ExtendedGuid &gosid,
                  QList<Content> &outlines, QList<Image> &pageImages);
    bool renderElements(const QList<OneStore::ExtendedGuid> &ids, int depth,
                        Content &c, HtmlWriter &writer,
                        ListCounters &counters);
    ListFormat listFormat(const OneStore::Object &oe);
    QString richTextHtml(const OneStore::PropertySet &ps);
    bool tableHtml(const OneStore::Object &table, Content &c, QString &html);
    Image readImage(const OneStore::Object &imageNode);
    const OneStore::Object *object(const OneStore::ExtendedGuid &oid);

    BranchItem *addBranch(BranchItem *parent, const QString &heading);
    void addContent(BranchItem *bi, const Content &c);
    void addImage(BranchItem *bi, const Image &img);
    bool unknownElement(quint32 jcid, const QString &context);
    void unsupportedElement(quint32 jcid);

    QString errorStringInt;

    // State while reading a page
    const OneStore::Reader *currentReader = nullptr;
    OneStore::ExtendedGuid currentSpace;
    QString context; //! Section and page for messages
    QSet<QString> warnedElements;
    int imageCounter = 0;
};

#endif
