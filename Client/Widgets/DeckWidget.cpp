module;
#include <cstdint>
#include <random>

#include <TGUI/TGUI.hpp>

module DeckWidget;

import Artwork;

static constexpr uint8_t kAscendingStart{ 1u };
static constexpr uint8_t kDescendingStart{ 100u };
static constexpr float kCardWidth{ 168.0f };
static constexpr int kCardsUnderTop{ 2 };

DeckWidget::DeckWidget(DeckType deckType, uint8_t deckId) :
	m_lastId{ deckType == DeckType::Ascending ? kAscendingStart : kDescendingStart },
	m_deckId{ deckId },
	m_deckType{ deckType }
{
	m_deckPanel = tgui::Panel::create({ 340, 440 });
	m_deckPanel->setOrigin(0.5f, 0.5f);
	m_deckPanel->getRenderer()->setBackgroundColor(tgui::Color::Transparent);

	m_validFrame = tgui::Picture::create("assets/images/match/highlightValid.png");
	m_backwardsFrame = tgui::Picture::create("assets/images/match/highlightTrick.png");
	for (const auto& frame : { m_validFrame, m_backwardsFrame })
	{
		frame->setSize("100%", "100%");
		frame->setVisible(false);
	}
	RenderDeck();
}

void DeckWidget::RenderDeck()
{
	m_deckPanel->removeAllWidgets();

	static std::mt19937 rng{ std::random_device{}() };
	std::uniform_real_distribution<float> rotation(-3.5f, 3.5f);

	if (m_lastId != kAscendingStart && m_lastId != kDescendingStart)
	{
		for (int i = 0; i < kCardsUnderTop; ++i)
		{
			auto card = Artwork::CreateCard(Artwork::CardFace(0u), kCardWidth);
			card->setPosition("50%", "50%");
			card->setRotation(rotation(rng));
			m_deckPanel->add(card);
		}
	}

	m_topCard = Artwork::CreateCard(Artwork::CardFace(m_lastId), kCardWidth);
	m_topCard->setPosition("50%", "50%");
	m_deckPanel->add(m_topCard);
	m_deckPanel->add(m_validFrame);
	m_deckPanel->add(m_backwardsFrame);
	ApplyHighlight(Highlight::None);
}

DeckWidget::DeckType DeckWidget::GetDeckType() const noexcept
{
	return m_deckType;
}

uint8_t DeckWidget::GetLastId() const noexcept
{
	return m_lastId;
}

uint8_t DeckWidget::GetDeckId() const noexcept
{
	return m_deckId;
}

tgui::Panel::Ptr DeckWidget::GetDeckPanel() const noexcept
{
	return m_deckPanel;
}

bool DeckWidget::IsBackwardsTrick(uint8_t cardId) const noexcept
{
	if (m_deckType == DeckType::Ascending) return cardId == m_lastId - 10;
	return cardId == m_lastId + 10;
}

void DeckWidget::SetLastId(uint8_t lastId)
{
	if (m_lastId == lastId) return;

	m_lastId = lastId;
	RenderDeck();
}

void DeckWidget::SetHighlight(bool canPlace, bool isBackwards)
{
	Highlight highlight{ Highlight::Refused };
	if (canPlace) highlight = isBackwards ? Highlight::Backwards : Highlight::Valid;
	if (highlight != m_highlight) ApplyHighlight(highlight);
}

void DeckWidget::ClearHighlight()
{
	if (m_highlight != Highlight::None) ApplyHighlight(Highlight::None);
}

void DeckWidget::ApplyHighlight(Highlight highlight)
{
	m_highlight = highlight;
	m_validFrame->setVisible(highlight == Highlight::Valid);
	m_backwardsFrame->setVisible(highlight == Highlight::Backwards);

	auto face = Artwork::CardFace(m_lastId);
	if (highlight == Highlight::Refused) face.setColor(tgui::Color(108, 108, 108));
	m_topCard->getRenderer()->setTexture(face);
}
