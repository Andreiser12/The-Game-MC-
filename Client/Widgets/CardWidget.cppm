module;
#include <cstdint>
#include <functional>
#include <memory>

#include <TGUI/TGUI.hpp>

export module CardWidget;

import DeckWidget;

export class CardWidget
{
public:
	explicit CardWidget(uint8_t id, float width);

	CardWidget(const CardWidget&) = delete;
	CardWidget& operator=(const CardWidget&) = delete;
	CardWidget(CardWidget&&) = delete;
	CardWidget& operator=(CardWidget&&) = delete;

	[[nodiscard]] tgui::Picture::Ptr GetWidget() const noexcept;
	[[nodiscard]] uint8_t GetId() const noexcept;
	[[nodiscard]] bool IsPlacedOnDeck() const noexcept;
	[[nodiscard]] bool IsDragging() const noexcept;

	void SetHome(tgui::Vector2f position, float rotation);
	void SetDraggable(bool draggable);
	void UpdateDragPosition(tgui::Vector2f mousePos);
	void CancelDrag();
	void CheckOnDeck(const std::shared_ptr<DeckWidget>& deckWidget);
	void MarkAsPlaced();

	std::function<void()> onPickup;
	std::function<void()> onReturnHome;
	std::function<bool(uint8_t cardId, std::shared_ptr<DeckWidget>)> onCardPlaced;

private:
	void OnMousePress(tgui::Vector2f mousePos);
	void OnMouseRelease();
	void ReturnHome();
	bool IsNearDeck(const tgui::Panel::Ptr& deck) const noexcept;

private:
	uint8_t m_id;
	tgui::Picture::Ptr m_card;

	bool m_isDragging{ false };
	bool m_isPlacedOnDeck{ false };
	tgui::Vector2f m_dragOffset;
	tgui::Vector2f m_homePosition;
	float m_homeRotation{ 0.0f };
	std::shared_ptr<DeckWidget> m_targetDeck{ nullptr };
};
