module;
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include <SFML/Graphics.hpp>
#include <TGUI/TGUI.hpp>
#include <TGUI/Backend/SFML-Graphics.hpp>

module SkyWidget;

namespace
{
	constexpr float kSkyWidth{ 1920.0f };
	constexpr float kSkyHeight{ 303.0f };
	constexpr float kBackgroundScale{ 0.75f };
	constexpr float kFlareSeconds{ 0.9f };

	const sf::Vector2f kMoonCenter{ 1652.0f, 126.0f };
	constexpr float kMoonRadius{ 92.0f };

	const sf::FloatRect kStarRect{ { 0.f, 0.f }, { 128.f, 128.f } };
	const sf::FloatRect kEmptyStarRect{ { 128.f, 0.f }, { 128.f, 128.f } };
	const sf::FloatRect kLineRect{ { 280.f, 8.f }, { 80.f, 112.f } };

	const std::vector<Constellation> kCardStars{
		{ { 268.f, 59.f }, { 289.f, 67.f }, { 306.f, 62.f }, { 329.f, 75.f }, { 344.f, 49.f }, { 359.f, 75.f }, { 383.f, 33.f } },
		{ { 443.f, 126.f }, { 469.f, 139.f }, { 492.f, 132.f }, { 515.f, 123.f }, { 533.f, 146.f }, { 561.f, 130.f }, { 585.f, 96.f } },
		{ { 638.f, 51.f }, { 666.f, 65.f }, { 681.f, 69.f }, { 706.f, 37.f }, { 721.f, 32.f }, { 748.f, 39.f }, { 764.f, 18.f } },
		{ { 843.f, 110.f }, { 861.f, 137.f }, { 886.f, 107.f }, { 912.f, 106.f }, { 932.f, 143.f }, { 955.f, 107.f }, { 983.f, 117.f } },
		{ { 1028.f, 47.f }, { 1050.f, 73.f }, { 1067.f, 33.f }, { 1093.f, 64.f }, { 1111.f, 29.f }, { 1135.f, 65.f }, { 1152.f, 63.f } },
		{ { 1228.f, 100.f }, { 1252.f, 76.f }, { 1269.f, 108.f }, { 1295.f, 120.f }, { 1313.f, 142.f }, { 1330.f, 101.f }, { 1348.f, 130.f } },
		{ { 1393.f, 35.f }, { 1407.f, 63.f }, { 1431.f, 71.f }, { 1445.f, 57.f }, { 1466.f, 66.f }, { 1485.f, 84.f }, { 1500.f, 64.f } },
		{ { 58.f, 228.f }, { 80.f, 205.f }, { 99.f, 211.f }, { 122.f, 194.f }, { 145.f, 236.f }, { 171.f, 236.f }, { 191.f, 236.f } },
		{ { 268.f, 211.f }, { 286.f, 161.f }, { 304.f, 200.f }, { 321.f, 177.f }, { 347.f, 208.f }, { 367.f, 225.f }, { 386.f, 217.f } },
		{ { 658.f, 184.f }, { 685.f, 165.f }, { 702.f, 174.f }, { 720.f, 161.f }, { 739.f, 182.f }, { 760.f, 166.f }, { 786.f, 201.f } },
		{ { 898.f, 188.f }, { 924.f, 211.f }, { 940.f, 192.f }, { 962.f, 201.f }, { 985.f, 200.f }, { 1011.f, 202.f }, { 1034.f, 150.f } },
		{ { 1068.f, 166.f }, { 1093.f, 190.f }, { 1108.f, 192.f }, { 1132.f, 151.f }, { 1153.f, 177.f }, { 1180.f, 165.f }, { 1201.f, 191.f } },
		{ { 1358.f, 222.f }, { 1380.f, 233.f }, { 1398.f, 233.f }, { 1424.f, 196.f }, { 1439.f, 196.f }, { 1461.f, 206.f }, { 1482.f, 161.f } },
		{ { 1438.f, 166.f }, { 1459.f, 163.f }, { 1474.f, 129.f }, { 1495.f, 138.f }, { 1520.f, 162.f }, { 1541.f, 178.f }, { 1563.f, 156.f } }
	};

	void AddQuad(sf::VertexArray& vertices, sf::Vector2f center, sf::Vector2f right,
		sf::Vector2f down, const sf::FloatRect& textureRect, sf::Color color)
	{
		const sf::Vector2f start{ textureRect.position };
		const sf::Vector2f end{ textureRect.position + textureRect.size };
		const sf::Vertex topLeft{ center - right - down, color, start };
		const sf::Vertex topRight{ center + right - down, color, { end.x, start.y } };
		const sf::Vertex bottomLeft{ center - right + down, color, { start.x, end.y } };
		const sf::Vertex bottomRight{ center + right + down, color, end };

		for (const auto& vertex : { topLeft, topRight, bottomLeft, topRight, bottomLeft, bottomRight })
		{
			vertices.append(vertex);
		}
	}
}

SkyWidget::SkyWidget() : SkyWidget{ kCardStars, 1.0f } {}

SkyWidget::SkyWidget(const std::vector<Constellation>& constellations, float starSize) :
	m_backgroundTexture{ "assets/images/match/background.jpg", false,
		{ {}, { static_cast<int>(kSkyWidth / kBackgroundScale), static_cast<int>(kSkyHeight / kBackgroundScale) } } },
	m_starsTexture{ "assets/images/match/stars.png" },
	m_moonTexture{ "assets/images/match/moon.png" },
	m_constellations{ constellations },
	m_starSize{ starSize }
{
	m_backgroundTexture.setSmooth(true);
	m_starsTexture.setSmooth(true);
	m_moonTexture.setSmooth(true);
	static_cast<void>(m_starsTexture.generateMipmap());
	static_cast<void>(m_moonTexture.generateMipmap());

	m_canvas = tgui::CanvasSFML::create({ kSkyWidth, kSkyHeight });
	m_canvas->setIgnoreMouseEvents(true);
	Render();
}

tgui::CanvasSFML::Ptr SkyWidget::GetCanvas() const noexcept
{
	return m_canvas;
}

void SkyWidget::SetLitStars(size_t litStars)
{
	if (litStars == m_litStars) return;

	m_firstNewStar = m_litStars;
	m_litStars = litStars;
	m_clock.restart();
}

void SkyWidget::SetMoonlight(float moonlight) noexcept
{
	m_moonlight = std::clamp(moonlight, 0.0f, 1.0f);
}

void SkyWidget::Twinkle() noexcept
{
	m_isTwinkling = true;
}

void SkyWidget::Render()
{
	m_canvas->clear();

	sf::Sprite background{ m_backgroundTexture };
	background.setScale({ kBackgroundScale, kBackgroundScale });
	m_canvas->draw(background);

	DrawStars();
	DrawMoon();
	m_canvas->display();
}

float SkyWidget::GetStarScale(size_t star) const
{
	const float seconds{ m_clock.getElapsedTime().asSeconds() };
	if (m_isTwinkling) return 1.2f + 0.4f * std::sin(seconds * 3.0f + star);
	if (star < m_firstNewStar) return 1.0f;
	return 1.0f + 1.6f * std::max(0.0f, 1.0f - seconds / kFlareSeconds);
}

void SkyWidget::DrawStars()
{
	sf::VertexArray lines{ sf::PrimitiveType::Triangles };
	sf::VertexArray stars{ sf::PrimitiveType::Triangles };

	size_t star{ 0u };
	for (const auto& constellation : m_constellations)
	{
		for (size_t i = 0; i < constellation.size(); ++i, ++star)
		{
			const bool isLit{ star < m_litStars };
			if (isLit && i > 0u)
			{
				const sf::Vector2f half{ (constellation[i] - constellation[i - 1u]) / 2.0f };
				AddQuad(lines, constellation[i - 1u] + half, half, half.normalized().perpendicular() * 2.0f,
					kLineRect, sf::Color(255, 255, 255, 150));
			}

			const float radius{ m_starSize * (isLit
				? (11.0f + star * 5u % 7u) * GetStarScale(star)
				: 7.0f) };
			AddQuad(stars, constellation[i], { radius, 0.0f }, { 0.0f, radius },
				isLit ? kStarRect : kEmptyStarRect,
				isLit ? sf::Color::White : sf::Color(255, 255, 255, 150));
		}
	}
	m_canvas->draw(lines, &m_starsTexture);
	m_canvas->draw(stars, &m_starsTexture);
}

void SkyWidget::DrawMoon()
{
	sf::Sprite moon{ m_moonTexture };
	const sf::Vector2f size{ m_moonTexture.getSize() };
	moon.setOrigin(size / 2.0f);
	moon.setPosition(kMoonCenter);
	moon.setScale({ 2.0f * kMoonRadius / size.x, 2.0f * kMoonRadius / size.y });
	m_canvas->draw(moon);

	if (m_moonlight >= 1.0f) return;

	constexpr int rows{ 64 };
	constexpr float softEdge{ 0.12f };
	const sf::Color night{ 10, 15, 50, 236 };
	const sf::Color light{ 10, 15, 50, 0 };
	sf::VertexArray shade{ sf::PrimitiveType::TriangleStrip };
	sf::VertexArray edge{ sf::PrimitiveType::TriangleStrip };

	for (int row = 0; row <= rows; ++row)
	{
		const float y{ 2.0f * row / rows - 1.0f };
		const float limb{ std::sqrt(std::max(0.0f, 1.0f - y * y)) };
		const float shadeEnd{ (1.0f - 2.0f * m_moonlight) * limb };
		const float lightStart{ std::min(limb, shadeEnd + softEdge * limb) };

		shade.append({ kMoonCenter + sf::Vector2f{ -limb, y } * kMoonRadius, night });
		shade.append({ kMoonCenter + sf::Vector2f{ shadeEnd, y } * kMoonRadius, night });
		edge.append({ kMoonCenter + sf::Vector2f{ shadeEnd, y } * kMoonRadius, night });
		edge.append({ kMoonCenter + sf::Vector2f{ lightStart, y } * kMoonRadius, light });
	}
	m_canvas->draw(shade);
	m_canvas->draw(edge);
}
