#ifndef IMAGE_CONTAINER_H
#define IMAGE_CONTAINER_H

#include <QGraphicsPixmapItem>
#include <QGraphicsScene>
#include <QGraphicsSvgItem>
#include <QSharedPointer>
#include <QSvgRenderer>

#include <memory>

#include "container.h"
#include "linkable-container.h"
#include "selectable-container.h"

class ImageItem;

/*! \brief Original data of an svg image and the renderer used to draw it
 *
 * Qt cannot write back an svg once it is parsed. So the original bytes are
 * kept in memory and written unchanged when saving. Images cloned with
 * ImageContainer::copy share the same SvgData.
 */
struct SvgData {
    QByteArray bytes;
    std::unique_ptr<QSvgRenderer> renderer;
};

/*! \brief Base class for images in containers, which can be pixmaps or svg
 *
 * ImageContainer is used both by items part of the map "tree" in
 * a ImageItem and also as flag  part of a FlagRow
 *
 * Both of these types are actually drawn onto the map
 */

class ImageContainer : public Container, public LinkableContainer, public SelectableContainer {
  public:
    enum ImageType { Undefined, Pixmap, SVG, ClonedSVG };

    ImageContainer();
    virtual ~ImageContainer();
    virtual QSvgRenderer* svgRenderer();
    virtual void copy(ImageContainer*);
    virtual void init();
    void setWidth(qreal w);
    void setScale(qreal f);
    qreal scale();
    void select();

    bool load(const QString &);
    bool save(const QString &);
    void setOriginalFilename(const QString &);
    QString originalFilename();
    QString extension();
    ImageType getType();
    QIcon getIcon();

    void setImageItem(ImageItem*);
    ImageItem* getImageItem();

    void linkTo(BranchContainer *pbc);
    void updateUpLink();
    void updateVisibility();
    void reposition();

  protected:
    ImageContainer::ImageType imageType;

    QString originalFilenameInt;

    QGraphicsSvgItem *svgItem;
    QSharedPointer<SvgData> svgData;  // Original svg, shared with clones

    QGraphicsPixmapItem *pixmapItem;

    qreal scaleFactorInt;

    ulong imageID;

    ImageItem *imageItem; // only used when part of ImageItem, not in FlagContainer
};
#endif
