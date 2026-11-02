#include "annotationitem.h"

#include "data/diagram/config.h"
#include "data/rail/railway.h"

#include <QBrush>
#include <QGraphicsRectItem>
#include <QGraphicsSimpleTextItem>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QStyleOptionGraphicsItem>

#include <algorithm>
#include <cmath>

namespace {
    /**
     * Padding of the optional text background around the text.
     */
    constexpr double TEXT_BACKGROUND_PADDING = 2.0;

    /**
     * Add the pen width to a rect so that the bound covers the stroked edge.
     */
    QRectF rectWithPen(const QRectF& rect, const QPen& pen)
    {
        if (pen.style() == Qt::NoPen || pen.widthF() <= 0)
            return rect;
        const double half = pen.widthF() / 2.0;
        return rect.adjusted(-half, -half, half, half);
    }
}

AnnotationItem::AnnotationItem(const RailAnnotation& annotation, Railway& railway,
    const Config& config, double start_y, int period_hours, QGraphicsItem* parent) :
    QGraphicsItem(parent),
    m_annotation(annotation),
    m_railway(railway),
    m_config(config),
    m_start_y(start_y),
    m_period_hours(period_hours)
{
    // Keep annotations above train lines and forbid regions, but below the
    // interactive overlays used by the diagram widget.
    setZValue(12);
    updateGeometry();
}

void AnnotationItem::setAnnotation(const RailAnnotation& annotation)
{
    m_annotation = annotation;
    updateGeometry();
}

void AnnotationItem::updateGeometry()
{
    prepareGeometryChange();

    clearItems();
    if (m_annotation.type() == AnnotationType::Rect)
        buildRect();
    else
        buildText();

    updateBoundingRect();
    update();
}

QRectF AnnotationItem::boundingRect() const
{
    return m_bounding_rect;
}

QPainterPath AnnotationItem::shape() const
{
    QPainterPath path;
    path.addRect(m_bounding_rect);
    return path;
}

void AnnotationItem::paint(QPainter* painter, const QStyleOptionGraphicsItem* option,
    QWidget* widget)
{
    Q_UNUSED(painter);
    Q_UNUSED(option);
    Q_UNUSED(widget);
}

double AnnotationItem::xFromTime(double time) const
{
    // Keep this consistent with DiagramWidget::calXFromStart().
    double sec = time - m_config.start_hour * 3600.0;
    if (sec < 0)
        sec += m_period_hours * 3600.0;
    return m_config.totalLeftMargin() + sec / m_config.seconds_per_pix;
}

double AnnotationItem::yFromCoeff(double coeff) const
{
    return m_start_y + m_railway.yValueFromCoeff(coeff, m_config);
}

double AnnotationItem::secondsToPixels(double seconds) const
{
    return seconds / m_config.seconds_per_pix;
}

double AnnotationItem::coeffHeightToPixels(double coeff_height) const
{
    // Use the Railway conversion instead of assuming a linear scale, so this
    // also follows any future change of the ordinate/mileage modes.
    return m_railway.yValueFromCoeff(m_annotation.y_coeff() + coeff_height, m_config)
        - m_railway.yValueFromCoeff(m_annotation.y_coeff(), m_config);
}

QList<AnnotationItem::RectSegment> AnnotationItem::rectSegments(
    double& x, double width) const
{
    QList<RectSegment> segments;
    const double left = m_config.totalLeftMargin();
    const double period_width = m_config.fullWidth(m_period_hours);
    const double visible_width = m_config.diagramWidth(m_period_hours);

    if (width < 0) {
        x += width;
        width = -width;
    }

    if (period_width <= 0 || visible_width <= 0) {
        if (width > 0)
            segments.append({ 0.0, width });
        else
            segments.append({ 0.0, 0.0 });
        return segments;
    }

    // Rectangles follow the periodic time range of the diagram. Normalize the
    // starting position into [left, left + period_width).
    double rel = std::fmod(x - left, period_width);
    if (rel < 0)
        rel += period_width;
    x = left + rel;

    const double visible_right = left + visible_width;

    if (width == 0) {
        // Keep zero-width rectangles visible as a vertical line.
        if (x >= left && x <= visible_right)
            segments.append({ 0.0, 0.0 });
        return segments;
    }

    // Clip a scene-coordinate interval to the visible diagram and convert it
    // to coordinates relative to the annotation anchor.
    auto add_interval = [&segments, &x, left, visible_right](double a, double b) {
        a = std::max(a, left);
        b = std::min(b, visible_right);
        if (b > a)
            segments.append({ a - x, b - a });
    };

    if (width >= period_width) {
        // The rectangle covers the whole period at least once.
        add_interval(left, visible_right);
        return segments;
    }

    for (double base = left; base < visible_right; base += period_width) {
        const double start = base + rel;
        const double end = start + width;
        const double period_right = base + period_width;

        if (end <= period_right) {
            add_interval(start, end);
        }
        else {
            // Crossing the periodic boundary: draw the right part, then the
            // left part starting from the left time line.
            add_interval(start, period_right);
            add_interval(base, base + (end - period_right));
        }
    }

    return segments;
}

void AnnotationItem::clearItems()
{
    for (auto* item : m_rect_items)
        delete item;
    m_rect_items.clear();

    if (m_text_background_item) {
        delete m_text_background_item;
        m_text_background_item = nullptr;
    }
    if (m_text_item) {
        delete m_text_item;
        m_text_item = nullptr;
    }
}

void AnnotationItem::buildRect()
{
    double x = xFromTime(m_annotation.timepoint());
    double y = yFromCoeff(m_annotation.y_coeff());
    double width = secondsToPixels(m_annotation.width());
    double height = coeffHeightToPixels(m_annotation.height());

    if (height < 0) {
        y += height;
        height = -height;
    }

    const auto segments = rectSegments(x, width);
    setPos(x, y);

    for (const auto& segment : segments) {
        auto* item = new QGraphicsRectItem(
            QRectF(segment.x, 0.0, segment.width, height), this);
        item->setPen(m_annotation.rect_pen());
        item->setBrush(m_annotation.rect_brush());
        item->setAcceptedMouseButtons(Qt::NoButton);
        m_rect_items.append(item);
    }
}

void AnnotationItem::buildText()
{
    // Text annotations do not follow the periodic boundary. Draw the text at
    // the coordinate given by calXFromStart(), even if it is outside the
    // diagram range.
    const double x = xFromTime(m_annotation.timepoint());
    const double y = yFromCoeff(m_annotation.y_coeff());
    setPos(x, y);

    m_text_item = new QGraphicsSimpleTextItem(m_annotation.text(), this);
    m_text_item->setFont(m_annotation.text_font());
    m_text_item->setBrush(QBrush(m_annotation.text_pen().color()));
    m_text_item->setAcceptedMouseButtons(Qt::NoButton);

    if (m_annotation.background()) {
        m_text_background_item = new QGraphicsRectItem(this);
        m_text_background_item->setPen(m_annotation.text_pen());
        m_text_background_item->setBrush(m_annotation.text_brush());
        m_text_background_item->setRect(
            m_text_item->boundingRect().adjusted(
                -TEXT_BACKGROUND_PADDING, -TEXT_BACKGROUND_PADDING,
                TEXT_BACKGROUND_PADDING, TEXT_BACKGROUND_PADDING));
        m_text_background_item->setZValue(-1);
        m_text_background_item->setAcceptedMouseButtons(Qt::NoButton);
    }
}

void AnnotationItem::updateBoundingRect()
{
    QRectF bounds;
    bool has_bounds = false;

    auto add_rect = [&bounds, &has_bounds](const QRectF& rect) {
        if (!has_bounds) {
            bounds = rect;
            has_bounds = true;
        }
        else {
            bounds = bounds.united(rect);
        }
    };

    for (const auto* item : m_rect_items)
        add_rect(rectWithPen(item->rect(), item->pen()));

    if (m_text_item)
        add_rect(m_text_item->boundingRect());

    if (m_text_background_item)
        add_rect(rectWithPen(m_text_background_item->rect(),
            m_text_background_item->pen()));

    m_bounding_rect = has_bounds ? bounds : QRectF();
}
