#include "Font.h"
#include <fstream>
#include "rapidjson/document.h"

class JsonError
{};

Font::Font(const char* atlasTextureFilePath, const char* atlasTextureJsonFilePath)
{
	m_atlasTexturePath = atlasTextureFilePath;

	std::ifstream file(atlasTextureJsonFilePath);
	std::string json((std::istreambuf_iterator<char>(file)),
	                 std::istreambuf_iterator<char>());

	rapidjson::Document doc;
	doc.Parse(json.c_str());

	if(doc.HasParseError())
	{
		throw JsonError{};
	}

	m_data = FontData{doc["atlas"]};
	m_metrics = Metrics{doc["metrics"]};

	const auto& glyphs = doc["glyphs"];
	for(const auto& glyph : glyphs.GetArray())
	{
		m_glyphs[glyph["unicode"].GetUint()] = Glyph{glyph};
	}
}
