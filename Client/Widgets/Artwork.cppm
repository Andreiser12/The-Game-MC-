module;
#include <cstdint>
#include <string>

#include <TGUI/TGUI.hpp>

export module Artwork;

export namespace Artwork
{
	tgui::Texture CardFace(uint8_t id);
	tgui::Texture CardBack();
	tgui::Texture RoundAvatar(const std::string& path);
	tgui::Picture::Ptr CreateCard(const tgui::Texture& texture, float width);
}
