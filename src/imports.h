#ifndef IMPORTS_H
#define IMPORTS_H

#include <iostream>
#include <QDir>
#include <QProgressDialog>
#include <QString>

#include "settings.h"

class VymModel;
class BranchItem;

namespace OneStore {
class Reader;
struct ExtendedGuid;
} // namespace OneStore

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
    bool unpackPackage(const QString &destPath);
    QStringList tocOrder(const QDir &dir);
    bool readNotebookDir(const QDir &dir, BranchItem *parent);
    bool readSection(const QString &path, BranchItem *parent);
    bool readPage(const OneStore::Reader &reader,
                  const OneStore::ExtendedGuid &gosid, const QString &context,
                  QStringList &outlines);
    bool readOutlineElements(const OneStore::Reader &reader,
                             const OneStore::ExtendedGuid &gosid,
                             const QList<OneStore::ExtendedGuid> &ids,
                             int depth, const QString &context,
                             QStringList &lines);
    BranchItem *addBranch(BranchItem *parent, const QString &heading);
    void setNoteText(BranchItem *bi, const QString &text);
    bool unknownElement(quint32 jcid, const QString &context);

    QString errorStringInt;
};

#endif
