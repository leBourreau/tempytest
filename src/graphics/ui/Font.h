#pragma once

#include "Glyph.h"
#include <unordered_map>
#include <string>
#include <vector>

struct FontData
{
	std::string m_type;
	size_t m_distanceRange = 0;
	size_t m_distanceRangeMiddle = 0;
	size_t size = 0;
	size_t width = 0;
	size_t height = 0;
	std::string yOrigin;

	FontData() = default;
	FontData(const rapidjson::Value& json) :
	    m_type(json["type"].GetString(), json["type"].GetStringLength()),
	    m_distanceRange(json["distanceRange"].GetUint()),
	    m_distanceRangeMiddle(json["distanceRangeMiddle"].GetUint()),
	    size(json["size"].GetUint()), width(json["width"].GetUint()),
	    height(json["height"].GetUint()),
	    yOrigin(json["yOrigin"].GetString(), json["yOrigin"].GetStringLength())
	{}
};

struct Metrics
{
	size_t m_emSize = 0;
	float m_lineHeight = 0;
	float m_ascender = 0;
	float m_descender = 0;
	float m_underlineY = 0;
	float m_underlineThickness = 0;

	Metrics() = default;
	Metrics(const rapidjson::Value& json) :
	    m_emSize(json["emSize"].GetUint()),
	    m_lineHeight(json["lineHeight"].GetFloat()),
	    m_ascender(json["ascender"].GetFloat()),
	    m_descender(json["descender"].GetFloat()),
	    m_underlineY(json["underlineY"].GetFloat()),
	    m_underlineThickness(json["underlineThickness"].GetFloat())
	{}
};

class Font
{
	std::string m_atlasTexturePath;
	std::unordered_map<uint32_t, Glyph> m_glyphs;
	FontData m_data;
	Metrics m_metrics;

public:
	Font() = delete;
	Font(const char* atlasTextureFilePath, const char* atlasTextureJsonFilePath);
	const Glyph& GetGlyph(uint32_t c) const
	{
		return m_glyphs.at(c);
	}
	const std::string& GetAtlasTexturePath() const { return m_atlasTexturePath; }
	float GetLineHeight() const { return m_metrics.m_lineHeight; }
	std::pair<float, float> GetUvCoord(float x, float y)
	{
		return {x / m_data.width, 1.0f - y / m_data.height};
	}
	float GetDistanceRange() const { return static_cast<float>(m_data.m_distanceRange); }
	float GetAtlasSize() const { return static_cast<float>(m_data.size); }
	float GetAtlasWidth() const { return static_cast<float>(m_data.width); }
	float GetAtlasHeight() const { return static_cast<float>(m_data.height); }
};
