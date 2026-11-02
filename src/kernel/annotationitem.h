#pragma once

#include <QGraphicsItem>
#include <QList>
#include <QRectF>

#include "data/rail/railannotation.h"

class Railway;
class QGraphicsRectItem;
class QGraphicsSimpleTextItem;
struct Config;

/**
 * 2026.11.02: Graphics item for railway annotations.
 *
 * The annotation data stores the time in seconds from 0:00 and the vertical
 * position as y_coeff. The item converts them into scene coordinates using the
 * current Config and Railway. For Rect annotations the horizontal range may
 * cross the periodic boundary of the diagram, in which case the rectangle is
 * split into two (or more) child rect items.
 */
class AnnotationItem : public QGraphicsItem
{
public:
    AnnotationItem(const RailAnnotation& annotation, Railway& railway,
        const Config& config, double start_y, int period_hours,
        QGraphicsItem* parent = nullptr);

    const RailAnnotation& annotation() const { return m_annotation; }
    void setAnnotation(const RailAnnotation& annotation);

    /**
     * Rebuild the child items. Call this if the config or railway data changed.
     */
    void updateGeometry();

    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
        QWidget* widget = nullptr) override;

private:
    struct RectSegment {
        double x;
        double width;
    };

    RailAnnotation m_annotation;
    Railway& m_railway;
    const Config& m_config;

    /**
     * Y coordinate of the railway's top edge in the scene.
     */
    double m_start_y;
    int m_period_hours;

    QList<QGraphicsRectItem*> m_rect_items;
    QGraphicsRectItem* m_text_background_item = nullptr;
    QGraphicsSimpleTextItem* m_text_item = nullptr;

    QRectF m_bounding_rect;

    double xFromTime(double time) const;
    double yFromCoeff(double coeff) const;
    double secondsToPixels(double seconds) const;
    double coeffHeightToPixels(double coeff_height) const;

    /**
     * Split the horizontal range [x, x+width] at the periodic boundary.
     * x is the scene x coordinate of the annotation; it is normalized into
     * the visible time range. The returned x values are relative to x.
     */
    QList<RectSegment> rectSegments(double& x, double width) const;

    void clearItems();
    void buildRect();
    void buildText();
    void updateBoundingRect();
};
