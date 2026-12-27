module;
#include <cstdint>

#include <TGUI/TGUI.hpp>

export module DeckWidget;

export class DeckWidget
{
public:
	enum class DeckType : uint8_t
	{
		Ascending,
		Descending
	};

	explicit DeckWidget(DeckType deckType, uint8_t deckId);

	DeckWidget(const DeckWidget&) = delete;
	DeckWidget& operator = (const DeckWidget&) = delete;
	DeckWidget(DeckWidget&&) = delete;
	DeckWidget& operator = (DeckWidget&&) = delete;

	[[nodiscard]] DeckType GetDeckType() const noexcept;
	[[nodiscard]] uint8_t GetLastId() const noexcept;
	[[nodiscard]] uint8_t GetDeckId() const noexcept;
	[[nodiscard]] tgui::Panel::Ptr GetDeckPanel() const noexcept;
	[[nodiscard]] bool IsBackwardsTrick(uint8_t cardId) const noexcept;

	void SetLastId(uint8_t lastId);
	void SetHighlight(bool canPlace, bool isBackwards = false);
	void ClearHighlight();

private:
	enum class Highlight : uint8_t
	{
		None,
		Valid,
		Backwards,
		Refused
	};

	void RenderDeck();
	void ApplyHighlight(Highlight highlight);

private:
	uint8_t m_lastId;
	uint8_t m_deckId;
	DeckType m_deckType;
	Highlight m_highlight{ Highlight::None };

	tgui::Panel::Ptr m_deckPanel;
	tgui::Picture::Ptr m_topCard;
	tgui::Picture::Ptr m_validFrame;
	tgui::Picture::Ptr m_backwardsFrame;
};
