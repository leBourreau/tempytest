#pragma once

#include <glm/vec2.hpp>
#include <rapidjson/document.h>
#include <stdexcept>

struct GlyphUVs
{
	glm::vec2 topLeft;
	glm::vec2 topRight;
	glm::vec2 bottomLeft;
	glm::vec2 bottomRight;
};

struct AtlasBounds
{
	float m_left = 0;
	float m_right = 0;
	float m_top = 0;
	float m_bottom = 0;

	AtlasBounds() = default;
	AtlasBounds(const rapidjson::Value& json) :
	    m_left(json["left"].GetFloat()), m_right(json["right"].GetFloat()),
	    m_top(json["top"].GetFloat()), m_bottom(json["bottom"].GetFloat())
	{}
};

struct PlaneBounds
{
	float m_left = 0;
	float m_right = 0;
	float m_top = 0;
	float m_bottom = 0;

	PlaneBounds() = default;
	PlaneBounds(const rapidjson::Value& json) :
	    m_left(json["left"].GetFloat()), m_right(json["right"].GetFloat()),
	    m_top(json["top"].GetFloat()), m_bottom(json["bottom"].GetFloat())
	{}
};

class Glyph
{
private:
	char m_character = 0;

public:
	AtlasBounds m_AtlasBounds;
	PlaneBounds m_PlaneBounds;
	float m_advance = 0;

public:
	Glyph() = default;
	GlyphUVs GetUVs(float atlasWidth, float atlasHeight) const
	{
		const float left = m_AtlasBounds.m_left / atlasWidth;
		const float right = m_AtlasBounds.m_right / atlasWidth;
		const float top = 1.0f - m_AtlasBounds.m_top / atlasHeight;
		const float bottom = 1.0f - m_AtlasBounds.m_bottom / atlasHeight;
		return {{left, top}, {right, top}, {left, bottom}, {right, bottom}};
	}

	explicit Glyph(const rapidjson::Value& json) :
	    m_character(static_cast<char>(json["unicode"].GetUint())),
	    m_advance(json["advance"].GetFloat()),
	    m_AtlasBounds(json.HasMember("atlasBounds") ? AtlasBounds(json["atlasBounds"]) : AtlasBounds{}),
	    m_PlaneBounds(json.HasMember("planeBounds") ? PlaneBounds(json["planeBounds"]) : PlaneBounds{})
	{}
};
