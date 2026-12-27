module;
#include <string>
#include <vector>
#include <memory>
#include <functional>
#include <array>
#include <optional>
#include <unordered_map>
#include <filesystem>

#include <SFML/System.hpp>
#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>

#include "TGUI/TGUI.hpp"
#include <TGUI/Backend/SFML-Graphics.hpp>

export module GamePanel;

import ApiClient;
import Utils;
import CardWidget;
import DeckWidget;
import PileWidget;
import SkyWidget;

export struct PlayerSlotWidget
{
	unsigned playerId;
	std::string username;
	float centerX;
	tgui::Label::Ptr nameLabel;
	tgui::Label::Ptr countLabel;
	std::vector<tgui::Picture::Ptr> cards;
	bool isActive{ true };
};

export class GamePanel
{
public:
	explicit GamePanel(tgui::Gui& gui, ApiClient& api, float musicVolume,
		std::function<void()>&& onExit,
		std::function<void()>&& onLocalPlayerLeft);

	GamePanel(const GamePanel&) = delete;
	GamePanel& operator=(const GamePanel&) = delete;

	GamePanel(GamePanel&&) = delete;
	GamePanel& operator=(GamePanel&&) = delete;

	void UpdateGame();
	void UpdateDecks();
	void UpdateHighlights();
	void UpdateEndTurnButton();
	void UpdateChat();
	void UpdateTableState();
	void UpdateTurnState();
	void UpdatePlayerStates();
	void UpdateTimer();
	void CheckGameResult();
	void SetupPlayerSlots();
	void OnGameStarted();
	void HandleMouseEvent(const sf::Event& event);
	void ResetAllDrags();
	void RemovePlacedCards();
	~GamePanel();

	void OnTurnTimeout();

	void MarkPlayerAsLeft(unsigned playerId);

private:
	void CreateTable();
	void CreateChat();
	void CreateButtons();
	void CreateStatusLabels();
	void AddAvatar(unsigned playerId, tgui::Vector2f position);
	void AddTeammate(const PlayerState& state, float centerX);
	void UpdateTeammateHand(PlayerSlotWidget& slot, size_t cardsCount);
	void SetChatVisible(bool isVisible);
	void SendChatMessage(const tgui::EditBox::Ptr& chatEditBox);
	void CreateMyHand();
	void LayoutMyHand();
	void ClearMyHand();
	void RebuildMyHand();
	void HandleGameResult(GameResult result);
	void ShowGameResultOverlay(GameResult result);

private:
	tgui::Gui& m_gui;
	tgui::Group::Ptr m_root;
	std::unordered_map<unsigned, PlayerSlotWidget> m_playerSlots;
	tgui::Group::Ptr m_teammateCards;
	tgui::Group::Ptr m_chatGroup;
	tgui::ChatBox::Ptr m_chat;
	tgui::Button::Ptr m_openChatButton;
	unsigned m_unreadMessages{ 0u };
	size_t m_cardsPlaced{ 0u };
	ApiClient& m_apiClient;
	std::function<void()> m_onExitToMenu;
	std::function<void()> m_onLocalPlayerLeft;

	inline static constexpr uint8_t kmaxChars{ 15u };
	inline static constexpr float kTurnDuration{ 60.0f };
	std::vector<std::shared_ptr<CardWidget>> m_myCards;
	std::array<std::shared_ptr<DeckWidget>, 4> m_decks;
	std::unique_ptr<PileWidget> m_pileWidget;
	std::unique_ptr<SkyWidget> m_sky;
	tgui::Button::Ptr m_endTurnButton;
	tgui::Button::Ptr m_leaveMatchButton;

	bool m_isMyTurn{ false };
	bool m_gameFinished{ false };
	bool m_isExiting{ false };

	tgui::Label::Ptr m_timerLabel;
	tgui::Label::Ptr m_turnLabel;
	tgui::Label::Ptr m_progressLabel;
	float m_timeLeft{ kTurnDuration };
	sf::Clock m_deltaTimeClock;

	sf::Music m_gameMusic;

	sf::SoundBuffer m_ExitButtonBuffer;
	sf::SoundBuffer m_clickBuffer;
	sf::SoundBuffer m_leaveBuffer;
	sf::SoundBuffer m_cardFlipBuffer;
	sf::SoundBuffer m_validMoveBuffer;
	sf::SoundBuffer m_specialMoveBuffer;
	sf::SoundBuffer m_errorMoveBuffer;
	sf::SoundBuffer m_timerTickBuffer;
	sf::SoundBuffer m_winBuffer;
	sf::SoundBuffer m_loseBuffer;

	sf::Sound m_uiSound;
	sf::Sound m_cardSound;
	sf::Sound m_feedbackSound;
	sf::Sound m_timerSound;
	sf::Sound m_ExitButtonSound;

	int m_lastTimerSecond{ -1 };

	float m_normalMusicVolume;
	bool m_isMusicDimmed{ false };
};
