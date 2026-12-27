module;
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>

#include <TGUI/TGUI.hpp>

module CardWidget;

import Artwork;

static constexpr float kDragRotation{ -4.0f };

CardWidget::CardWidget(uint8_t id, float width) :
	m_id{ id },
	m_card{ Artwork::CreateCard(Artwork::CardFace(id), width) }
{
	m_card->onMousePress([this](tgui::Vector2f mousePos) { OnMousePress(mousePos); });
	m_card->onMouseRelease([this]() { OnMouseRelease(); });
}

tgui::Picture::Ptr CardWidget::GetWidget() const noexcept
{
	return m_card;
}

uint8_t CardWidget::GetId() const noexcept
{
	return m_id;
}

bool CardWidget::IsPlacedOnDeck() const noexcept
{
	return m_isPlacedOnDeck;
}

bool CardWidget::IsDragging() const noexcept
{
	return m_isDragging;
}

void CardWidget::SetHome(tgui::Vector2f position, float rotation)
{
	m_homePosition = position;
	m_homeRotation = rotation;
	if (m_isDragging) return;

	m_card->setPosition(position);
	m_card->setRotation(rotation);
}

void CardWidget::SetDraggable(bool draggable)
{
	m_card->setMouseCursor(draggable ? tgui::Cursor::Type::Hand : tgui::Cursor::Type::Arrow);
}

void CardWidget::UpdateDragPosition(tgui::Vector2f mousePos)
{
	if (!m_isDragging) return;
	m_card->setPosition(mousePos - m_card->getParent()->getAbsolutePosition() - m_dragOffset);
}

void CardWidget::CancelDrag()
{
	if (m_isDragging) ReturnHome();
}

void CardWidget::CheckOnDeck(const std::shared_ptr<DeckWidget>& deckWidget)
{
	if (!m_isDragging) return;

	if (IsNearDeck(deckWidget->GetDeckPanel())) m_targetDeck = deckWidget;
	else if (m_targetDeck == deckWidget) m_targetDeck = nullptr;
}

void CardWidget::MarkAsPlaced()
{
	m_isPlacedOnDeck = true;
}

void CardWidget::OnMousePress(tgui::Vector2f mousePos)
{
	if (onPickup) onPickup();
	m_isDragging = true;
	m_dragOffset = mousePos - m_card->getSize() / 2.0f;
	m_card->setRotation(kDragRotation);
	m_card->moveToFront();
}

void CardWidget::OnMouseRelease()
{
	if (!m_isDragging) return;

	if (m_targetDeck && onCardPlaced && onCardPlaced(m_id, m_targetDeck))
	{
		m_isDragging = false;
		m_isPlacedOnDeck = true;
		m_targetDeck = nullptr;
		m_card->setVisible(false);
		return;
	}
	ReturnHome();
}

void CardWidget::ReturnHome()
{
	m_isDragging = false;
	m_targetDeck = nullptr;
	m_card->setPosition(m_homePosition);
	m_card->setRotation(m_homeRotation);
	if (onReturnHome) onReturnHome();
}

bool CardWidget::IsNearDeck(const tgui::Panel::Ptr& deck) const noexcept
{
	const tgui::Vector2f distance{ m_card->getPosition() - deck->getPosition() };
	const tgui::Vector2f cardSize{ m_card->getSize() };
	return std::abs(distance.x) < cardSize.x * 0.6f && std::abs(distance.y) < cardSize.y * 0.7f;
}
