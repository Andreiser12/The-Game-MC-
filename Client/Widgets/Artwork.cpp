module;
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <numbers>
#include <string>
#include <unordered_map>

#include <SFML/Graphics.hpp>
#include <TGUI/TGUI.hpp>

module Artwork;

namespace
{
	constexpr float kCardWidth{ 336.0f };
	constexpr float kCardHeight{ 532.0f };
	constexpr float kCardMargin{ 16.0f };
	constexpr float kCardRadius{ 18.0f };
	constexpr unsigned kAvatarSize{ 160u };
	constexpr sf::Vector2u kTextureSize{
		static_cast<unsigned>(kCardWidth + 2.0f * kCardMargin),
		static_cast<unsigned>(kCardHeight + 2.0f * kCardMargin)
	};
	const sf::ContextSettings kSmoothEdges{ 0u, 0u, 8u };

	sf::ConvexShape CreateRoundedShape(float grow)
	{
		constexpr size_t cornerPoints{ 8u };
		const sf::Vector2f center{ sf::Vector2f{ kTextureSize } / 2.0f };
		const float radius{ kCardRadius + grow };
		const sf::Vector2f inner{
			kCardWidth / 2.0f + grow - radius,
			kCardHeight / 2.0f + grow - radius
		};

		sf::ConvexShape shape{ 4u * cornerPoints };
		for (size_t i = 0; i < 4u * cornerPoints; ++i)
		{
			const size_t corner{ i / cornerPoints };
			const float step{ static_cast<float>(i % cornerPoints) / (cornerPoints - 1u) };
			const float angle{ (corner + step) * std::numbers::pi_v<float> / 2.0f };
			const sf::Vector2f side{
				(corner == 0u || corner == 3u) ? 1.0f : -1.0f,
				(corner < 2u) ? 1.0f : -1.0f
			};
			shape.setPoint(i, center + sf::Vector2f{
				side.x * inner.x + radius * std::cos(angle),
				side.y * inner.y + radius * std::sin(angle) });
		}
		return shape;
	}

	void DrawCardBase(sf::RenderTexture& target, const sf::Texture& texture,
		const sf::IntRect& textureRect, sf::Color edgeColor)
	{
		target.clear(sf::Color::Transparent);
		for (float grow = kCardMargin; grow > 0.0f; grow -= 2.0f)
		{
			auto shadow = CreateRoundedShape(grow);
			shadow.setFillColor(sf::Color(0, 0, 0, 22));
			target.draw(shadow);
		}

		auto card = CreateRoundedShape(0.0f);
		card.setTexture(&texture);
		card.setTextureRect(textureRect);
		card.setOutlineThickness(-2.0f);
		card.setOutlineColor(edgeColor);
		target.draw(card);
	}

	void DrawNumber(sf::RenderTexture& target, const sf::Font& font, uint8_t id,
		unsigned size, sf::Vector2f position, sf::Color color, float rotation)
	{
		sf::Text text{ font, std::to_string(id), size };
		const auto bounds = text.getLocalBounds();
		text.setOrigin(bounds.position + bounds.size / 2.0f);
		text.setPosition(position);
		text.setRotation(sf::degrees(rotation));
		text.setFillColor(color);
		target.draw(text);
	}

	tgui::Texture ToTexture(sf::RenderTexture& target)
	{
		target.display();
		const sf::Image image{ target.getTexture().copyToImage() };
		tgui::Texture texture;
		texture.loadFromPixelData(image.getSize(), image.getPixelsPtr());
		return texture;
	}
}

namespace Artwork
{
	tgui::Texture CardFace(uint8_t id)
	{
		static std::unordered_map<uint8_t, tgui::Texture> faces;
		if (auto it = faces.find(id); it != faces.end()) return it->second;

		static const sf::Font font{ "assets/fonts/Cinzel-Regular.ttf" };
		static const sf::Texture paper{ "assets/images/cardFrontSide.png" };

		sf::RenderTexture target{ kTextureSize, kSmoothEdges };
		DrawCardBase(target, paper, { { 14, 6 }, { 470, 746 } }, sf::Color(120, 104, 78));

		if (id != 0u)
		{
			const sf::Vector2f center{ sf::Vector2f{ kTextureSize } / 2.0f };
			const sf::Vector2f corner{ kCardWidth * 0.29f, kCardHeight * 0.39f };
			const sf::Color ink{ 26, 29, 69 };
			const sf::Color cornerInk{ 122, 42, 32 };
			DrawNumber(target, font, id, 164u, center, ink, 0.0f);
			DrawNumber(target, font, id, 60u, center - corner, cornerInk, 0.0f);
			DrawNumber(target, font, id, 60u, center + corner, cornerInk, 180.0f);
		}
		return faces.emplace(id, ToTexture(target)).first->second;
	}

	tgui::Texture CardBack()
	{
		static tgui::Texture back;
		if (back.getData()) return back;

		const sf::Texture picture{ "assets/images/cardBackside.png" };
		const sf::IntRect pictureRect{ {}, sf::Vector2i{ picture.getSize() } };

		sf::RenderTexture target{ kTextureSize, kSmoothEdges };
		DrawCardBase(target, picture, pictureRect, sf::Color(96, 106, 170));

		auto light = CreateRoundedShape(-2.0f);
		light.setTexture(&picture);
		light.setTextureRect(pictureRect);
		light.setFillColor(sf::Color(140, 140, 140));
		target.draw(light, sf::BlendAdd);

		back = ToTexture(target);
		return back;
	}

	tgui::Texture RoundAvatar(const std::string& path)
	{
		sf::Texture picture;
		if (!picture.loadFromFile(path)) return {};
		picture.setSmooth(true);
		static_cast<void>(picture.generateMipmap());

		const sf::Vector2i size{ picture.getSize() };
		const int side{ std::min(size.x, size.y) };

		sf::RenderTexture target{ { kAvatarSize, kAvatarSize }, kSmoothEdges };
		target.clear(sf::Color::Transparent);

		sf::CircleShape circle{ kAvatarSize / 2.0f, 64u };
		circle.setTexture(&picture);
		circle.setTextureRect({ { (size.x - side) / 2, (size.y - side) / 2 }, { side, side } });
		circle.setOutlineThickness(-8.0f);
		circle.setOutlineColor(sf::Color(214, 158, 96));
		target.draw(circle);
		return ToTexture(target);
	}

	tgui::Picture::Ptr CreateCard(const tgui::Texture& texture, float width)
	{
		const float scale{ width / kCardWidth };
		auto card = tgui::Picture::create(texture);
		card->setSize(kTextureSize.x * scale, kTextureSize.y * scale);
		card->setOrigin(0.5f, 0.5f);
		return card;
	}
}
