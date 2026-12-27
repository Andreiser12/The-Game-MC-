module;
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <array>
#include <optional>
#include <unordered_map>
#include <algorithm>
#include <cmath>
#include <filesystem>

#include <SFML/System.hpp>
#include <SFML/Window.hpp>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

#include <TGUI/TGUI.hpp>
#include <TGUI/Backend/SFML-Graphics.hpp>

module GamePanel;

import ApiClient;
import Utils;
import CardWidget;
import DeckWidget;
import PileWidget;
import SkyWidget;
import Artwork;

static constexpr size_t kTotalCards = 98;
static constexpr float kDeckCenterY{ 563.0f };
static constexpr std::array<float, 4> kDeckCentersX{ 548.0f, 754.0f, 1166.0f, 1372.0f };
static constexpr float kPileCenterX{ 960.0f };
static constexpr float kHandCardWidth{ 156.0f };
static constexpr float kTeammateCardWidth{ 74.0f };

static const tgui::Color kActiveText{ 255, 214, 92 };
static const tgui::Color kWarningText{ 255, 128, 96 };
static const tgui::Color kSystemInk{ 32, 72, 138 };

static float GetTeammateCenterX(size_t index, size_t count)
{
	static constexpr std::array<float, 4> spacings{ 0.0f, 540.0f, 460.0f, 350.0f };
	const float middle{ (count - 1u) / 2.0f };
	return 960.0f + (index - middle) * spacings[std::min(count, spacings.size()) - 1u];
}

GamePanel::GamePanel(tgui::Gui& gui, ApiClient& api, float musicVolume,
	std::function<void()>&& onExit, std::function<void()>&& onLocalPlayerLeft) :
	m_gui{ gui },
	m_apiClient{ api },
	m_onExitToMenu{ std::move(onExit) },
	m_onLocalPlayerLeft{ std::move(onLocalPlayerLeft) },
	m_ExitButtonSound{ m_ExitButtonBuffer },
	m_uiSound{ m_clickBuffer },
	m_cardSound{ m_cardFlipBuffer },
	m_timerSound{ m_timerTickBuffer },
	m_feedbackSound{ m_validMoveBuffer },
	m_normalMusicVolume{ musicVolume }
{
	if (m_gameMusic.openFromFile("assets/sounds/game_panel_sound.ogg"))
	{
		m_gameMusic.setLooping(true);
		m_gameMusic.setVolume(m_normalMusicVolume);
		m_gameMusic.play();
	}

	m_ExitButtonBuffer.loadFromFile("assets/sounds/press_button_sound.wav");
	m_clickBuffer.loadFromFile("assets/sounds/end_turn.wav");
	m_leaveBuffer.loadFromFile("assets/sounds/press_button_sound.wav");
	m_cardFlipBuffer.loadFromFile("assets/sounds/pickup_card.wav");
	m_validMoveBuffer.loadFromFile("assets/sounds/valid_card.wav");
	m_specialMoveBuffer.loadFromFile("assets/sounds/backwards_trick.wav");
	m_errorMoveBuffer.loadFromFile("assets/sounds/invalid_card.wav");
	m_timerTickBuffer.loadFromFile("assets/sounds/timer_sound.wav");
	m_winBuffer.loadFromFile("assets/sounds/game_win.wav");
	m_loseBuffer.loadFromFile("assets/sounds/game_lost.wav");

	m_uiSound.setBuffer(m_clickBuffer);
	m_cardSound.setBuffer(m_cardFlipBuffer);
	m_timerSound.setBuffer(m_timerTickBuffer);

	m_root = tgui::Group::create({ "100%", "100%" });
	m_gui.add(m_root, "GameRoot");

	CreateTable();
	CreateChat();
	CreateButtons();
	CreateStatusLabels();
}

void GamePanel::CreateTable()
{
	auto background = tgui::Picture::create("assets/images/match/background.jpg");
	background->setSize({ "100%", "100%" });
	m_root->add(background);

	m_sky = std::make_unique<SkyWidget>();
	m_root->add(m_sky->GetCanvas());

	m_teammateCards = tgui::Group::create({ "100%", "100%" });
	m_teammateCards->setIgnoreMouseEvents(true);
	m_root->add(m_teammateCards);

	auto tableEdge = tgui::Picture::create(
		tgui::Texture{ "assets/images/match/background.jpg", { 0, 404, 2560, 120 } });
	tableEdge->setPosition(0, 303);
	tableEdge->setSize(1920, 90);
	m_root->add(tableEdge);

	for (size_t deckId = 0; deckId < m_decks.size(); ++deckId)
	{
		const auto deckType = deckId < 2u ? DeckWidget::DeckType::Ascending : DeckWidget::DeckType::Descending;
		m_decks[deckId] = std::make_shared<DeckWidget>(deckType, deckId);
		m_decks[deckId]->GetDeckPanel()->setPosition(kDeckCentersX[deckId], kDeckCenterY);
		m_root->add(m_decks[deckId]->GetDeckPanel());
	}

	m_pileWidget = std::make_unique<PileWidget>();
	m_pileWidget->GetPilePanel()->setPosition(kPileCenterX, kDeckCenterY);
	m_root->add(m_pileWidget->GetPilePanel());
}

void GamePanel::CreateChat()
{
	m_chatGroup = tgui::Group::create({ 362, 402 });
	m_chatGroup->setPosition(14, 574);
	m_chatGroup->getRenderer()->setFont("assets/fonts/Sanchez-Regular.ttf");
	m_root->add(m_chatGroup);

	auto paper = tgui::Picture::create("assets/images/match/chatPaper.png");
	paper->setSize({ "100%", "100%" });
	m_chatGroup->add(paper);

	m_chat = tgui::ChatBox::create();
	m_chat->setPosition(36, 62);
	m_chat->setSize(290, 242);
	m_chat->setTextSize(20);
	m_chat->getRenderer()->setBackgroundColor(tgui::Color::Transparent);
	m_chat->getRenderer()->setBorders(0);
	m_chatGroup->add(m_chat);

	auto chatEditBox = tgui::EditBox::create();
	chatEditBox->setPosition(40, 314);
	chatEditBox->setSize(212, 44);
	chatEditBox->setMaximumCharacters(500);
	chatEditBox->setDefaultText("Write a message");
	Utils::StylePaperField(chatEditBox, 20);
	chatEditBox->getRenderer()->setBorders({ 0, 2, 0, 0 });
	chatEditBox->onReturnKeyPress([this, chatEditBox]() { SendChatMessage(chatEditBox); });
	m_chatGroup->add(chatEditBox);

	auto sendButton = tgui::Button::create("Send");
	sendButton->setPosition(258, 318);
	sendButton->setSize(72, 40);
	Utils::StylePaperButton(sendButton);
	sendButton->onPress([this, chatEditBox]() { SendChatMessage(chatEditBox); });
	m_chatGroup->add(sendButton);

	auto hideChatButton = tgui::Button::create("Hide");
	hideChatButton->setPosition(258, 26);
	hideChatButton->setSize(72, 34);
	Utils::StylePaperButton(hideChatButton);
	hideChatButton->onPress([this]() { SetChatVisible(false); });
	m_chatGroup->add(hideChatButton);

	m_openChatButton = tgui::Button::create("Chat");
	m_openChatButton->setPosition(40, 938);
	m_openChatButton->setSize(172, 56);
	m_openChatButton->setVisible(false);
	Utils::StylePlankButton(m_openChatButton, 23);
	m_openChatButton->onPress([this]() { SetChatVisible(true); });
	m_root->add(m_openChatButton);
}

void GamePanel::CreateButtons()
{
	m_endTurnButton = tgui::Button::create("End turn");
	m_endTurnButton->setPosition(1520, 906);
	m_endTurnButton->setSize(290, 88);
	m_endTurnButton->setEnabled(false);
	Utils::StylePlankButton(m_endTurnButton, 32);
	m_endTurnButton->onPress([this]()
		{
			m_uiSound.setBuffer(m_clickBuffer);
			m_uiSound.play();

			auto drawnCards = m_apiClient.EndTurn();
			if (!drawnCards) return;

			m_isMyTurn = false;
			RebuildMyHand();
			m_endTurnButton->setEnabled(false);
		});
	m_root->add(m_endTurnButton);

	m_leaveMatchButton = tgui::Button::create("Leave");
	m_leaveMatchButton->setPosition(40, 34);
	m_leaveMatchButton->setSize(172, 56);
	Utils::StylePlankButton(m_leaveMatchButton, 23);
	m_leaveMatchButton->onPress([this]()
		{
			m_isExiting = true;
			m_uiSound.setBuffer(m_leaveBuffer);
			m_uiSound.play();
			m_apiClient.StopNetworkLoop();
			m_apiClient.LeaveMatch();
			if (m_onLocalPlayerLeft) m_onLocalPlayerLeft();
		});
	m_root->add(m_leaveMatchButton);
}

void GamePanel::CreateStatusLabels()
{
	m_timerLabel = Utils::CreateLabel({ 1790.0f, 126.0f }, 54, Utils::kLightText);
	m_root->add(m_timerLabel);

	m_progressLabel = Utils::CreateLabel({ 126.0f, 116.0f }, 21, Utils::kLightText);
	m_progressLabel->getRenderer()->setFont("assets/fonts/Sanchez-Regular.ttf");
	m_root->add(m_progressLabel);

	m_turnLabel = Utils::CreateLabel({ 1665.0f, 866.0f }, 24, Utils::kLightText);
	m_turnLabel->getRenderer()->setFont("assets/fonts/Sanchez-Regular.ttf");
	m_root->add(m_turnLabel);
}

void GamePanel::UpdateGame()
{
	if (m_gameFinished)
	{
		UpdateDecks();
		UpdatePlayerStates();
		m_sky->Render();
		return;
	}

	RemovePlacedCards();
	UpdateDecks();
	UpdateHighlights();
	UpdateChat();
	UpdateEndTurnButton();
	UpdateTurnState();
	UpdateTableState();
	UpdatePlayerStates();
	UpdateTimer();
	m_sky->Render();

	if (!m_isExiting) CheckGameResult();
}

void GamePanel::UpdateDecks()
{
	auto decksState = m_apiClient.SnapshotDecks();
	if (!decksState) return;

	m_cardsPlaced = 0u;
	for (const auto& deckState : decksState.value())
	{
		m_cardsPlaced += deckState.size;
		if (deckState.deckId < m_decks.size())
		{
			m_decks[deckState.deckId]->SetLastId(deckState.topCardId);
		}
	}

	m_sky->SetLitStars(m_cardsPlaced);
	m_progressLabel->setText(std::to_string(m_cardsPlaced) + " of " + std::to_string(kTotalCards) + " cards");
}

void GamePanel::UpdateEndTurnButton()
{
	auto endTurnState = m_apiClient.SnapshotEndTurnState();
	if (!endTurnState) return;
	m_endTurnButton->setEnabled(endTurnState->canEndTurn);

	if (!m_isMyTurn) return;

	const int cardsRequired{ endTurnState->minRequiredCards - endTurnState->cardsPlaced };
	if (cardsRequired > 1) m_turnLabel->setText("Your turn: play " + std::to_string(cardsRequired) + " more cards");
	else if (cardsRequired == 1) m_turnLabel->setText("Your turn: play 1 more card");
	else m_turnLabel->setText("Play more cards or end your turn");
}

void GamePanel::UpdateChat()
{
	auto newMessages = m_apiClient.SnapshotNewChat();
	if (!newMessages) return;

	for (const auto& chatMessage : newMessages.value())
	{
		if (chatMessage.isSystem)
		{
			m_chat->addLine(chatMessage.message, kSystemInk);
		}
		else
		{
			m_chat->addLine(chatMessage.username + ": " + chatMessage.message, Utils::kInk);
		}
		if (!m_chatGroup->isVisible()) ++m_unreadMessages;
	}
	if (m_unreadMessages > 0u) m_openChatButton->setText("Chat (" + std::to_string(m_unreadMessages) + ")");
}

void GamePanel::SetChatVisible(bool isVisible)
{
	m_chatGroup->setVisible(isVisible);
	m_openChatButton->setVisible(!isVisible);
	m_openChatButton->setText("Chat");
	m_unreadMessages = 0u;
}

void GamePanel::SendChatMessage(const tgui::EditBox::Ptr& chatEditBox)
{
	const std::string message{ chatEditBox->getText().toStdString() };
	if (message.empty() || message.size() > 500) return;

	if (!m_apiClient.SendChatMessage(message, false))
	{
		m_chat->addLine("[Error]: Message has not been sent", tgui::Color::Red);
	}
	chatEditBox->setText("");
}

void GamePanel::UpdateTableState()
{
	auto tableState = m_apiClient.SnapshotGameTableState();
	if (!tableState) return;
	m_pileWidget->UpdatePile(tableState->drawPileCount);
}

void GamePanel::UpdateTurnState()
{
	auto turnState = m_apiClient.SnapshotTurnState();
	if (!turnState) return;

	bool serverSaysItIsMyTurn{ turnState.value().isMyTurn };

	if (serverSaysItIsMyTurn && !m_isMyTurn) m_timeLeft = kTurnDuration;

	m_isMyTurn = turnState.value().isMyTurn;

	for (auto& card : m_myCards)
	{
		card->SetDraggable(m_isMyTurn);
	}

	const std::string& currentPlayerName = turnState.value().currentUsername;
	if (!m_isMyTurn)
	{
		m_turnLabel->setText(Utils::TruncateText(tgui::String(currentPlayerName), kmaxChars) + " is playing");
	}

	for (auto& [playerId, slot] : m_playerSlots)
	{
		if (!slot.isActive) continue;
		slot.nameLabel->getRenderer()->setTextColor(
			slot.username == currentPlayerName ? kActiveText : Utils::kLightText);
	}
}

void GamePanel::UpdatePlayerStates()
{
	const auto& playerStates = m_apiClient.SnapshotPlayerStates();
	if (!playerStates) return;

	for (const auto& state : playerStates.value())
	{
		if (!state.isInMatch)
		{
			MarkPlayerAsLeft(state.playerId);
			continue;
		}

		auto it = m_playerSlots.find(state.playerId);
		if (it != m_playerSlots.end() && it->second.countLabel)
		{
			UpdateTeammateHand(it->second, state.cardsCount);
		}
	}
}

void GamePanel::UpdateTimer()
{
	float deltaTime{ m_deltaTimeClock.restart().asSeconds() };

	if (m_isMyTurn)
	{
		m_timeLeft -= deltaTime;

		if (m_timeLeft <= 0.0f)
		{
			m_timeLeft = 0.0f;
			OnTurnTimeout();
		}

		uint8_t currentSeconds{ static_cast<uint8_t>(m_timeLeft) };
		m_timerLabel->setText(std::to_string(currentSeconds));
		m_timerLabel->getRenderer()->setTextColor(currentSeconds <= 10u ? kWarningText : Utils::kLightText);
		m_sky->SetMoonlight(m_timeLeft / kTurnDuration);

		if (currentSeconds <= 10u && currentSeconds >= 0u)
		{
			if (!m_isMusicDimmed)
			{
				m_gameMusic.setVolume(m_normalMusicVolume / 5.0f);
				m_isMusicDimmed = true;
			}

			if (currentSeconds != m_lastTimerSecond)
			{
				m_timerSound.setPitch(1.0f + (10 - currentSeconds) * 0.05f);
				m_timerSound.play();
				m_lastTimerSecond = currentSeconds;
			}
		}
		else
		{
			m_lastTimerSecond = -1;
			if (m_isMusicDimmed)
			{
				m_gameMusic.setVolume(m_normalMusicVolume);
				m_isMusicDimmed = false;
			}
		}
	}
	else
	{
		m_timerLabel->setText("");
		m_sky->SetMoonlight(1.0f);

		if (m_isMusicDimmed)
		{
			m_gameMusic.setVolume(m_normalMusicVolume);
			m_isMusicDimmed = false;
		}
	}
}

void GamePanel::CheckGameResult()
{
	const auto gameResultOpt = m_apiClient.SnapshotGameResult();
	if (gameResultOpt && gameResultOpt.value() != GameResult::Ongoing)
	{
		m_gameFinished = true;
		HandleGameResult(gameResultOpt.value());
	}
}

void GamePanel::SetupPlayerSlots()
{
	auto playerStatesOpt = m_apiClient.GetPlayerStates();
	if (!playerStatesOpt) return;
	auto playerStates = playerStatesOpt.value();
	const std::string currentPlayer = m_apiClient.GetUsername();
	auto it = std::find_if(playerStates.begin(), playerStates.end(),
		[&](const PlayerState& ps)
		{
			return ps.username == currentPlayer;
		});
	if (it != playerStates.end())
	{
		std::rotate(playerStates.begin(), it, playerStates.end());
	}

	if (playerStates.empty()) return;

	const auto& myState = playerStates.front();
	auto nameLabel = tgui::Label::create(Utils::TruncateText(tgui::String(myState.username), kmaxChars));
	nameLabel->setPosition(1622, 798);
	nameLabel->setOrigin(0.0f, 0.5f);
	nameLabel->getRenderer()->setTextSize(30);
	nameLabel->getRenderer()->setTextColor(Utils::kLightText);
	m_root->add(nameLabel);
	AddAvatar(myState.playerId, { 1580.0f, 798.0f });
	m_playerSlots[myState.playerId] = PlayerSlotWidget{
		.playerId = myState.playerId,
		.username = myState.username,
		.nameLabel = nameLabel
	};
	CreateMyHand();

	const size_t teammatesCount{ playerStates.size() - 1u };
	for (size_t index = 0; index < teammatesCount; ++index)
	{
		AddTeammate(playerStates[index + 1u], GetTeammateCenterX(index, teammatesCount));
	}
}

void GamePanel::AddTeammate(const PlayerState& state, float centerX)
{
	auto& slot = m_playerSlots[state.playerId];
	slot.playerId = state.playerId;
	slot.username = state.username;
	slot.centerX = centerX;

	AddAvatar(state.playerId, { centerX - 88.0f, 366.0f });

	slot.nameLabel = tgui::Label::create(Utils::TruncateText(tgui::String(state.username), kmaxChars));
	slot.nameLabel->setPosition(centerX - 50.0f, 352);
	slot.nameLabel->setOrigin(0.0f, 0.5f);
	slot.nameLabel->getRenderer()->setTextSize(27);
	slot.nameLabel->getRenderer()->setTextColor(Utils::kLightText);
	m_root->add(slot.nameLabel);

	slot.countLabel = tgui::Label::create();
	slot.countLabel->setPosition(centerX - 50.0f, 381);
	slot.countLabel->setOrigin(0.0f, 0.5f);
	slot.countLabel->getRenderer()->setFont("assets/fonts/Sanchez-Regular.ttf");
	slot.countLabel->getRenderer()->setTextSize(20);
	slot.countLabel->getRenderer()->setTextColor(Utils::kMutedText);
	m_root->add(slot.countLabel);

	UpdateTeammateHand(slot, state.cardsCount);
}

void GamePanel::AddAvatar(unsigned playerId, tgui::Vector2f position)
{
	auto avatar = Utils::CreateAvatar(m_apiClient, playerId, 58.0f);
	avatar->setPosition(position);
	m_root->add(avatar);
}

void GamePanel::UpdateTeammateHand(PlayerSlotWidget& slot, size_t cardsCount)
{
	if (slot.cards.size() == cardsCount && !slot.countLabel->getText().empty()) return;

	for (const auto& card : slot.cards) m_teammateCards->remove(card);
	slot.cards.clear();
	slot.countLabel->setText(std::to_string(cardsCount) + (cardsCount == 1u ? " card" : " cards"));

	constexpr float pivotY{ 375.0f };
	constexpr float pivotDistance{ 92.0f };
	for (size_t i = 0; i < cardsCount; ++i)
	{
		const float offset{ i - (cardsCount - 1.0f) / 2.0f };
		const sf::Angle angle{ sf::degrees(offset * 6.5f) };

		auto card = Artwork::CreateCard(Artwork::CardBack(), kTeammateCardWidth);
		card->setPosition(
			slot.centerX + offset * 25.0f + pivotDistance * std::sin(angle.asRadians()),
			pivotY + offset * offset * 2.2f - pivotDistance * std::cos(angle.asRadians()));
		card->setRotation(angle.asDegrees());
		m_teammateCards->add(card);
		slot.cards.emplace_back(card);
	}
}

void GamePanel::OnGameStarted()
{
	SetupPlayerSlots();
}

void GamePanel::HandleMouseEvent(const sf::Event& event)
{
	const auto* mouseMove{ event.getIf<sf::Event::MouseMoved>() };
	if (!mouseMove || !m_isMyTurn) return;

	const tgui::Vector2f mousePos{ m_gui.mapPixelToCoords(mouseMove->position) };

	const auto it = std::ranges::find_if(m_myCards,
		[](const auto& card) { return card->IsDragging(); });
	if (it == m_myCards.end()) return;

	const auto& card = *it;
	card->UpdateDragPosition(mousePos);
	for (const auto& deck : m_decks) card->CheckOnDeck(deck);
}

void GamePanel::UpdateHighlights()
{
	const auto it = std::ranges::find_if(m_myCards,
		[](const auto& card) { return card->IsDragging(); });
	if (it == m_myCards.end())
	{
		for (const auto& deck : m_decks) deck->ClearHighlight();
		return;
	}

	const uint8_t cardId{ (*it)->GetId() };
	const auto validDecks = m_apiClient.SnapshotValidDecks(cardId);
	if (!validDecks) return;

	for (const auto& deck : m_decks)
	{
		const bool isBackwards{ deck->IsBackwardsTrick(cardId) };
		deck->SetHighlight(isBackwards || validDecks.value()[deck->GetDeckId()], isBackwards);
	}
}

void GamePanel::ResetAllDrags()
{
	for (auto& card : m_myCards)
	{
		card->CancelDrag();
	}
}

void GamePanel::RemovePlacedCards()
{
	const auto removedCards = std::erase_if(m_myCards,
		[this](const std::shared_ptr<CardWidget>& card)
		{
			if (!card->IsPlacedOnDeck()) return false;
			m_root->remove(card->GetWidget());
			return true;
		});
	if (removedCards > 0u) LayoutMyHand();
}

GamePanel::~GamePanel()
{
	m_gameMusic.stop();
	if (m_root) m_gui.remove(m_root);
}

void GamePanel::OnTurnTimeout()
{
	m_isMyTurn = false;

	auto endTurnState = m_apiClient.GetEndTurnState();
	if (endTurnState && !endTurnState.value().canEndTurn)
	{
		const uint8_t cardsRequired =
			endTurnState.value().minRequiredCards - endTurnState.value().cardsPlaced;
		auto aiCardsOpt = m_apiClient.GetAICards(cardsRequired);
		if (!aiCardsOpt) return;

		for (const auto& [cardId, deckId] : aiCardsOpt.value())
		{
			if (!m_apiClient.PlayCard(cardId, deckId)) return;

			for (auto& card : m_myCards)
			{
				if (cardId == card->GetId())
				{
					if (deckId < m_decks.size())
					{
						m_decks[deckId]->SetLastId(cardId);
						card->MarkAsPlaced();
					}
					break;
				}
			}
		}
		const std::string message{ "[AI]: Placed " + std::to_string(cardsRequired) +
			" card(s) automatically" };
		m_apiClient.SendChatMessage(message, true);
	}

	auto drawnCards = m_apiClient.EndTurn();
	if (drawnCards)
	{
		RebuildMyHand();
		m_endTurnButton->setEnabled(false);
	}
}

void GamePanel::CreateMyHand()
{
	const auto& playerCards = m_apiClient.GetPlayerCards();
	if (!playerCards) return;

	for (const uint8_t playerCard : playerCards.value())
	{
		auto card = std::make_shared<CardWidget>(playerCard, kHandCardWidth);

		card->onPickup = [this]()
			{
				if (m_cardSound.getStatus() != sf::SoundSource::Status::Playing)
				{
					m_cardSound.setBuffer(m_cardFlipBuffer);
					m_cardSound.setPitch(1.0f + (rand() % 10) / 100.f);
					m_cardSound.play();
				}
			};

		card->onReturnHome = [this]()
			{
				for (const auto& deck : m_decks) deck->ClearHighlight();
				LayoutMyHand();
			};

		card->onCardPlaced = [this](uint8_t cardId, std::shared_ptr<DeckWidget> deck)
			{
				const bool isBackwards{ deck->IsBackwardsTrick(cardId) };
				const bool success{ m_apiClient.PlayCard(cardId, deck->GetDeckId()) };

				m_feedbackSound.stop();
				if (!success) m_feedbackSound.setBuffer(m_errorMoveBuffer);
				else m_feedbackSound.setBuffer(isBackwards ? m_specialMoveBuffer : m_validMoveBuffer);
				m_feedbackSound.play();

				if (success) deck->SetLastId(cardId);
				return success;
			};

		card->SetDraggable(true);
		m_root->add(card->GetWidget());
		m_myCards.emplace_back(card);
	}
	LayoutMyHand();
}

void GamePanel::LayoutMyHand()
{
	const float middle{ (m_myCards.size() - 1.0f) / 2.0f };
	for (size_t i = 0; i < m_myCards.size(); ++i)
	{
		const float offset{ i - middle };
		m_myCards[i]->SetHome({ 960.0f + offset * 132.0f, 985.0f + offset * offset * 5.0f }, offset * 2.6f);
		m_myCards[i]->GetWidget()->moveToFront();
	}
}

void GamePanel::ClearMyHand()
{
	for (auto& card : m_myCards)
	{
		m_root->remove(card->GetWidget());
	}
	m_myCards.clear();
}

void GamePanel::RebuildMyHand()
{
	ClearMyHand();
	CreateMyHand();
}

void GamePanel::HandleGameResult(GameResult result)
{
	m_gameMusic.stop();

	for (auto& card : m_myCards)
	{
		card->SetDraggable(false);
	}

	m_endTurnButton->setEnabled(false);
	m_leaveMatchButton->setVisible(false);
	m_timerLabel->setText("");
	if (result == GameResult::Won) m_sky->Twinkle();
	if (result == GameResult::Lost) m_sky->SetMoonlight(0.0f);
	ShowGameResultOverlay(result);
}

void GamePanel::ShowGameResultOverlay(GameResult result)
{
	auto overlay = tgui::Panel::create({ 1920, 777 });
	overlay->setPosition(0, 303);
	overlay->getRenderer()->setBackgroundColor(tgui::Color(5, 8, 30, 170));

	auto dialog = tgui::Group::create({ 800, 450 });
	dialog->setPosition("50%", "46%");
	dialog->setOrigin(0.5f, 0.5f);

	auto paper = tgui::Picture::create("assets/images/match/resultPaper.png");
	paper->setSize({ "100%", "100%" });

	auto titleLabel = Utils::CreateLabel({ 400.0f, 132.0f }, 64, Utils::kInk);
	auto descriptionLabel = Utils::CreateLabel({ 400.0f, 224.0f }, 25, Utils::kInk);
	descriptionLabel->getRenderer()->setFont("assets/fonts/Sanchez-Regular.ttf");

	m_feedbackSound.stop();

	switch (result)
	{
	case GameResult::Won:
		titleLabel->setText("Victory!");
		titleLabel->getRenderer()->setTextColor(tgui::Color(140, 88, 12));
		descriptionLabel->setText("All 98 cards are on the table.");
		m_feedbackSound.setBuffer(m_winBuffer);
		m_feedbackSound.play();
		break;
	case GameResult::Lost:
		titleLabel->setText("Defeat");
		titleLabel->getRenderer()->setTextColor(tgui::Color(146, 36, 28));
		descriptionLabel->setText("No moves left. You placed " + std::to_string(m_cardsPlaced) +
			" of " + std::to_string(kTotalCards) + " cards.");
		m_feedbackSound.setBuffer(m_loseBuffer);
		m_feedbackSound.play();
		break;
	case GameResult::NotEnoughPlayers:
		titleLabel->setText("Match ended");
		titleLabel->getRenderer()->setTextColor(kSystemInk);
		descriptionLabel->setText("Not enough players left to continue.");
		break;

	default:
		titleLabel->setText("Game over");
		descriptionLabel->setText("The session has ended.");
		break;
	}

	auto backToMenuButton = tgui::Button::create("Back to menu");
	backToMenuButton->setSize(320, 84);
	backToMenuButton->setPosition("50%", 324);
	backToMenuButton->setOrigin(0.5f, 0.5f);
	Utils::StylePlankButton(backToMenuButton, 28);
	backToMenuButton->onPress([this]()
		{
			m_ExitButtonSound.play();
			if (m_onExitToMenu) m_onExitToMenu();
		});

	dialog->add(paper);
	dialog->add(titleLabel);
	dialog->add(descriptionLabel);
	dialog->add(backToMenuButton);
	overlay->add(dialog);

	m_root->add(overlay);
}

void GamePanel::MarkPlayerAsLeft(unsigned playerId)
{
	auto it = m_playerSlots.find(playerId);
	if (it == m_playerSlots.end()) return;

	auto& slot = it->second;
	if (!slot.isActive) return;

	slot.isActive = false;
	for (const auto& card : slot.cards) m_teammateCards->remove(card);
	slot.cards.clear();

	if (slot.countLabel) slot.countLabel->setText("left the match");
	slot.nameLabel->getRenderer()->setTextColor(tgui::Color(150, 138, 128));
}
