module;
#include <cstddef>
#include <vector>

#include <SFML/Graphics.hpp>
#include <TGUI/TGUI.hpp>
#include <TGUI/Backend/SFML-Graphics.hpp>

export module SkyWidget;

export using Constellation = std::vector<sf::Vector2f>;

export class SkyWidget
{
public:
	SkyWidget();
	explicit SkyWidget(const std::vector<Constellation>& constellations, float starSize);

	SkyWidget(const SkyWidget&) = delete;
	SkyWidget& operator=(const SkyWidget&) = delete;
	SkyWidget(SkyWidget&&) = delete;
	SkyWidget& operator=(SkyWidget&&) = delete;

	[[nodiscard]] tgui::CanvasSFML::Ptr GetCanvas() const noexcept;

	void SetLitStars(size_t litStars);
	void SetMoonlight(float moonlight) noexcept;
	void Twinkle() noexcept;
	void Render();

private:
	void DrawStars();
	void DrawMoon();
	[[nodiscard]] float GetStarScale(size_t star) const;

private:
	tgui::CanvasSFML::Ptr m_canvas;
	sf::Texture m_backgroundTexture;
	sf::Texture m_starsTexture;
	sf::Texture m_moonTexture;

	std::vector<Constellation> m_constellations;
	float m_starSize;
	size_t m_litStars{ 0u };
	size_t m_firstNewStar{ 0u };
	float m_moonlight{ 1.0f };
	bool m_isTwinkling{ false };
	sf::Clock m_clock;
};
