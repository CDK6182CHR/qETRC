#include "railannotation.h"

#include <QColor>
#include <QJsonObject>

namespace {

QJsonObject penToJson(const QPen& pen)
{
	QJsonObject obj;
	obj.insert("color", pen.color().name(QColor::HexArgb));
	obj.insert("width", pen.widthF());
	obj.insert("style", static_cast<int>(pen.style()));
	return obj;
}

QPen penFromJson(const QJsonObject& obj)
{
	QColor color(obj.value("color").toString("#ff000000"));
	QPen pen(color, obj.value("width").toDouble(1.0),
		static_cast<Qt::PenStyle>(
			obj.value("style").toInt(static_cast<int>(Qt::SolidLine))));
	return pen;
}

QJsonObject brushToJson(const QBrush& brush)
{
	QJsonObject obj;
	obj.insert("color", brush.color().name(QColor::HexArgb));
	obj.insert("style", static_cast<int>(brush.style()));
	return obj;
}

QBrush brushFromJson(const QJsonObject& obj)
{
	QColor color(obj.value("color").toString("#ff000000"));
	return QBrush(color, static_cast<Qt::BrushStyle>(
		obj.value("style").toInt(static_cast<int>(Qt::NoBrush))));
}

}

void RailAnnotation::fromJson(const QJsonObject& obj)
{
	m_type = static_cast<AnnotationType>(
		obj.value("type").toInt(static_cast<int>(AnnotationType::Rect)));
	m_timepoint = obj.value("time").toDouble();
	m_y_coeff = obj.value("y_coeff").toDouble();

	m_width = obj.value("width").toDouble();
	m_height = obj.value("height").toDouble();
	m_rect_pen = penFromJson(obj.value("rect_pen").toObject());
	m_rect_brush = brushFromJson(obj.value("rect_brush").toObject());

	m_background = obj.value("background").toBool(false);
	m_text = obj.value("text").toString();
	m_text_font.fromString(obj.value("text_font").toString());
	m_text_pen = penFromJson(obj.value("text_pen").toObject());
	m_text_brush = brushFromJson(obj.value("text_brush").toObject());
}

QJsonObject RailAnnotation::toJson() const
{
	QJsonObject obj;
	obj.insert("type", static_cast<int>(m_type));
	obj.insert("time", m_timepoint);
	obj.insert("y_coeff", m_y_coeff);

	obj.insert("width", m_width);
	obj.insert("height", m_height);
	obj.insert("rect_pen", penToJson(m_rect_pen));
	obj.insert("rect_brush", brushToJson(m_rect_brush));

	obj.insert("background", m_background);
	obj.insert("text", m_text);
	obj.insert("text_font", m_text_font.toString());
	obj.insert("text_pen", penToJson(m_text_pen));
	obj.insert("text_brush", brushToJson(m_text_brush));
	return obj;
}
