module;
#define NOMINMAX
#include <string>
#include <vector>
#include <memory>
#include <optional>
#include <array>
#include <mutex>
#include <atomic>
#include <thread>
#include <unordered_map>
#include <fstream>
#include <cstdint>
#include <utility>

#include <cpr/cpr.h>
#include "crow.h"

export module ApiClient;

import UserProfile;

export enum class ClientEvent : uint8_t
{
	None,
	PlayerLeft,
	LobbyClosed,
	HostLeftLobby,
	MatchStarted
};

export enum class LoginResult : uint8_t
{
	Success,
	UserNotFound,
	AlreadyLoggedIn,
	NetworkError
};

export enum class GameResult : uint8_t
{
	Ongoing,
	Won,
	Lost,
	NotEnoughPlayers
};

export enum class LeaveMatchResult : uint8_t
{
	Success,
	NotInLobby,
	AlreadyLeft
};

export struct ChatMessage 
{
	unsigned id;
	std::string username;
	std::string message;
	bool isSystem;

	ChatMessage(unsigned i, std::string u, std::string m, bool system) :
		id(i),
		username(std::move(u)),
		message(std::move(m)),
		isSystem(system)
	{}
};

export struct DeckState
{
	uint8_t deckId;
	uint8_t topCardId;
	uint8_t size;
};

export struct GameTableState
{
	int drawPileCount{ 0 };
};

export struct EndTurnState
{
	unsigned playerId;
	bool canEndTurn;
	uint8_t cardsPlaced;
	uint8_t minRequiredCards;
};

export struct TurnState
{
	bool isMyTurn;
	unsigned currentPlayerId;
	std::string currentUsername;
};

export struct LobbyPlayer
{
	unsigned playerId;
	std::string username;

	bool operator==(const LobbyPlayer&) const = default;
};

export struct PlayerState
{
	unsigned playerId;
	std::string username;
	bool isInMatch;
	size_t cardsCount;
};

export enum class JoinLobbyResult : uint8_t
{
	Success,
	LobbyNotFound,
	LobbyFull,
	GameAlreadyStarted,
	NetworkError
};

export class ApiClient
{
public:
	explicit ApiClient(const std::string& serverURL);

	[[nodiscard]] bool IsServerAvailable() const;
	[[nodiscard]] LoginResult Login(const std::string& username);
	[[nodiscard]] std::optional<std::string> Register(const std::string& username);
	[[nodiscard]] bool Logout();
	[[nodiscard]] bool IsLoggedIn();
	[[nodiscard]] bool DeleteAccount();

	[[nodiscard]] std::optional<std::string>
		CreateLobby(const std::string& username) const;
	[[nodiscard]] JoinLobbyResult
		JoinLobbyValidated(const std::string& lobbyId, const std::string& username);
	[[nodiscard]] bool LeaveLobby(const std::string& lobbyId, unsigned playerId);
	[[nodiscard]] std::optional<crow::json::rvalue>
		GetLobbyInfo(const std::string& lobbyId) const;
	[[nodiscard]] std::vector<LobbyPlayer> GetLobbyPlayers(const std::string& lobbyId) const;

	[[nodiscard]] bool StartMatch(const std::string& lobbyId, unsigned playerId) const;
	[[nodiscard]] std::optional<LeaveMatchResult> LeaveMatch();
	[[nodiscard]] std::optional<std::vector<PlayerState>> GetPlayerStates() const;

	[[nodiscard]] bool SendChatMessage(const std::string& message, bool isSystem) const;
	[[nodiscard]] std::optional<std::vector<ChatMessage>> GetNewMessages(unsigned afterId);

	[[nodiscard]] bool PlayCard(uint8_t cardId, uint8_t deckId) const;
	[[nodiscard]] std::optional<std::vector<uint8_t>> EndTurn();
	[[nodiscard]] std::optional<std::vector<DeckState>> GetDecksState() const;
	[[nodiscard]] std::optional<EndTurnState> GetEndTurnState() const;
	[[nodiscard]] std::optional<std::vector<uint8_t>> GetPlayerCards() const;
	[[nodiscard]] std::optional<std::array<bool, 4>> GetValidDecks(uint8_t cardId) const;
	[[nodiscard]] std::optional<GameResult> GetGameResult(const std::string& lobbyId) const;
	[[nodiscard]] std::optional<TurnState> GetTurnState() const;
	[[nodiscard]] std::optional<std::vector<std::pair<uint8_t, uint8_t>>> GetAICards(uint8_t cardsRequired) const;

	[[nodiscard]] bool SendPing(const std::string& lobbyId, unsigned playerId) const;

	void StartNetworkLoop();
	void StopNetworkLoop();

	[[nodiscard]] ClientEvent GetEvent() const;
	void ClearEvent();

	[[nodiscard]] std::string GetUsername() const;
	[[nodiscard]] unsigned GetPlayerId() const;
	[[nodiscard]] std::string GetLobbyId() const;
	[[nodiscard]] std::optional<UserProfile> GetUserProfile(unsigned playerId) const;
	[[nodiscard]] bool DownloadAvatar(unsigned playerId, const std::string& localPath);
	[[nodiscard]] bool UpdateAvatar(const std::string& imagePath);
	[[nodiscard]] bool IsGameActive() const;

	void SetLobbyId(const std::string& lobbyId);
	void SetGameActive(bool active);
	void ResetMatchState();

	[[nodiscard]] std::vector<LobbyPlayer> SnapshotPlayers() const;
	[[nodiscard]] std::optional<std::array<bool, 4>> SnapshotValidDecks(uint8_t cardId) const;
	[[nodiscard]] std::optional<std::vector<ChatMessage>> SnapshotNewChat();
	[[nodiscard]] std::optional<std::vector<DeckState>> SnapshotDecks() const;
	[[nodiscard]] std::optional<GameTableState> GetTableState(const std::string& lobbyId) const;
	[[nodiscard]] std::optional<EndTurnState> SnapshotEndTurnState() const;
	[[nodiscard]] std::optional<GameTableState> SnapshotGameTableState() const;
	[[nodiscard]] std::optional<TurnState> SnapshotTurnState() const;
	[[nodiscard]] std::optional<GameResult> SnapshotGameResult() const;
	[[nodiscard]] std::optional<std::vector<PlayerState>> SnapshotPlayerStates() const;

	[[nodiscard]] std::optional<GameResult> ParseGameResult(const std::string& result) const;

private:
	ApiClient() = delete;
	ApiClient(const ApiClient&) = delete;
	ApiClient& operator= (const ApiClient&) = delete;

	ApiClient(ApiClient&&) = delete;
	ApiClient& operator= (ApiClient&&) = delete;

	void UpdateValidDecks();

private:
	std::string m_serverURL;

	mutable std::mutex m_mutex;
	mutable std::mutex m_cacheMutex;

	std::string m_username;
	std::string m_lobbyId;
	unsigned m_playerId{};

	std::atomic<ClientEvent> m_event{ ClientEvent::None };
	std::atomic<bool> m_isGameActive{};
	std::atomic<unsigned> m_afterChatId{};

	std::jthread m_netThread;

	std::vector<LobbyPlayer> m_cachedPlayers;
	std::optional<std::vector<ChatMessage>> m_cachedChat;
	std::optional<std::vector<DeckState>> m_cachedDecks;
	std::optional<GameTableState> m_cachedGameTableState;
	std::optional<EndTurnState> m_cachedEndTurnState;
	std::optional<TurnState> m_cachedTurnState;
	std::optional<GameResult> m_cachedGameResult;
	std::optional<std::vector<PlayerState>> m_cachedPlayerStates;
	std::unordered_map<uint8_t, std::optional<std::array<bool, 4>>> m_cachedValidDecks;
};
