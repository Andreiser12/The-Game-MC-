module;
#include <random>
#include <string>

#include <TGUI/TGUI.hpp>

module PileWidget;

import Artwork;

static constexpr float kCardWidth{ 168.0f };

PileWidget::PileWidget()
{
	m_pilePanel = tgui::Panel::create({ 240, 400 });
	m_pilePanel->setOrigin(0.5f, 0.5f);
	m_pilePanel->getRenderer()->setBackgroundColor(tgui::Color::Transparent);
	m_pilePanel->getRenderer()->setFont("assets/fonts/Sanchez-Regular.ttf");
}

tgui::Panel::Ptr PileWidget::GetPilePanel() const noexcept
{
	return m_pilePanel;
}

void PileWidget::UpdatePile(int cardCount)
{
	if (m_lastCardCount == cardCount) return;
	m_lastCardCount = cardCount;

	m_pilePanel->removeAllWidgets();

	int visualLayers{ 6 };
	if (cardCount <= 1) visualLayers = cardCount;
	else if (cardCount <= 10) visualLayers = 2;
	else if (cardCount <= 30) visualLayers = 4;

	static std::mt19937 rng{ std::random_device{}() };
	std::uniform_real_distribution<float> rotation(-1.2f, 1.2f);

	for (int i = 0; i < visualLayers; ++i)
	{
		auto card = Artwork::CreateCard(Artwork::CardBack(), kCardWidth);
		card->setPosition(120.0f + i * 1.6f, 200.0f - i * 2.4f);
		if (i < visualLayers - 1) card->setRotation(rotation(rng));
		m_pilePanel->add(card);
	}

	auto countLabel = tgui::Label::create(cardCount > 0 ? std::to_string(cardCount) + " left" : "No cards left");
	countLabel->setPosition(120, 379);
	countLabel->setOrigin(0.5f, 0.5f);
	countLabel->getRenderer()->setTextSize(23);
	countLabel->getRenderer()->setTextColor(tgui::Color(255, 227, 179));
	m_pilePanel->add(countLabel);
}
