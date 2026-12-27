module;
#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>
#include <TGUI/TGUI.hpp>
#include <TGUI/Backend/SFML-Graphics.hpp>

module HostPanel;

import Artwork;
import Utils;

static constexpr size_t kMinPlayers{ 2u };
static constexpr size_t kMaxPlayers{ 5u };
static constexpr uint8_t kMaxNameLength{ 15u };
static constexpr float kFirstSeatX{ 435.0f };
static constexpr float kSeatSpacing{ 350.0f };
static constexpr float kSeatY{ 246.0f };
static constexpr float kAvatarSize{ 112.0f };
static const sf::Time kCopiedDuration{ sf::seconds(2.0f) };

static const std::vector<Constellation> kPlayerStars{
	{ { 610.f, 60.f }, { 775.f, 142.f }, { 950.f, 58.f }, { 1130.f, 138.f }, { 1310.f, 46.f } }
};

HostPanel::HostPanel(tgui::Gui& gui, ApiClient& api, sf::Sound& clickSound) :
	m_gui{ gui },
	m_apiClient{ api },
	m_clickSound{ clickSound }
{
	m_copyClock.reset();

	const std::string lobbyId{ m_apiClient.GetLobbyId() };
	const auto info = m_apiClient.GetLobbyInfo(lobbyId);
	if (info && info->has("host_id")) m_hostId = static_cast<unsigned>((*info)["host_id"].i());

	m_root = tgui::Group::create({ "100%", "100%" });
	m_gui.add(m_root);
	CreateTable();
	CreateSeats();
	CreateCodePaper();
	CreateControls();
	RefreshPlayers(m_apiClient.GetLobbyPlayers(lobbyId));

	m_apiClient.StopNetworkLoop();
	m_apiClient.ResetMatchState();
	m_apiClient.StartNetworkLoop();
}

HostPanel::~HostPanel()
{
	m_gui.remove(m_root);
}

LobbyAction HostPanel::Update()
{
	if (m_copyClock.getElapsedTime() > kCopiedDuration)
	{
		m_copyButton->setText("Copy code");
		m_copyClock.reset();
	}
	RefreshPlayers(m_apiClient.SnapshotPlayers());
	m_sky->Render();
	return std::exchange(m_action, LobbyAction::None);
}

void HostPanel::CreateTable()
{
	auto background = tgui::Picture::create("assets/images/menu/background.jpg");
	background->setSize({ "100%", "100%" });
	m_root->add(background);

	m_sky = std::make_unique<SkyWidget>(kPlayerStars, 1.8f);
	m_root->add(m_sky->GetCanvas());

	constexpr std::array<float, 4> rotations{ -9.0f, -2.0f, -6.0f, -4.0f };
	for (size_t i = 0; i < rotations.size(); ++i)
	{
		auto card = Artwork::CreateCard(Artwork::CardBack(), 168.0f);
		card->setPosition(300.0f + i * 2.0f, 640.0f - i * 3.0f);
		card->setRotation(rotations[i]);
		m_root->add(card);
	}
}

void HostPanel::CreateSeats()
{
	for (size_t i = 0; i < m_seats.size(); ++i)
	{
		auto& seat = m_seats[i];
		const float centerX{ kFirstSeatX + i * kSeatSpacing };

		seat.emptyPlace = tgui::Panel::create({ kAvatarSize, kAvatarSize });
		seat.emptyPlace->setPosition(centerX, kSeatY);
		seat.emptyPlace->setOrigin(0.5f, 0.5f);
		seat.emptyPlace->getRenderer()->setBackgroundColor(tgui::Color(10, 16, 58, 150));
		seat.emptyPlace->getRenderer()->setBorders(3);
		seat.emptyPlace->getRenderer()->setBorderColor(tgui::Color(169, 179, 230, 130));
		seat.emptyPlace->getRenderer()->setRoundedBorderRadius(kAvatarSize / 2.0f);
		m_root->add(seat.emptyPlace);

		seat.nameLabel = Utils::CreateLabel({ centerX, 352.0f }, 28, Utils::kMutedText);
		seat.roleLabel = Utils::CreateBodyLabel({ centerX, 384.0f }, 20, Utils::kMutedText);
		m_root->add(seat.nameLabel);
		m_root->add(seat.roleLabel);
		ClearSeat(seat);
	}

	auto avatar = Utils::CreateAvatar(m_apiClient, m_apiClient.GetPlayerId(), 58.0f);
	avatar->setPosition(1580, 798);
	m_root->add(avatar);

	auto nameLabel = Utils::CreateLabel({ 1622.0f, 798.0f }, 30, Utils::kLightText,
		Utils::TruncateText(m_apiClient.GetUsername(), kMaxNameLength));
	nameLabel->setOrigin(0.0f, 0.5f);
	m_root->add(nameLabel);
}

void HostPanel::CreateCodePaper()
{
	auto paper = tgui::Group::create({ 640, 360 });
	paper->setPosition(960, 620);
	paper->setOrigin(0.5f, 0.5f);
	m_root->add(paper);

	auto picture = tgui::Picture::create("assets/images/match/resultPaper.png");
	picture->setSize({ "100%", "100%" });
	paper->add(picture);

	paper->add(Utils::CreateBodyLabel({ 320.0f, 70.0f }, 26, Utils::kMutedInk, "Lobby code"));
	paper->add(Utils::CreateBodyLabel({ 320.0f, 150.0f }, 84, Utils::kInk, m_apiClient.GetLobbyId()));

	m_copyButton = tgui::Button::create("Copy code");
	m_copyButton->setSize(280, 80);
	m_copyButton->setPosition(320, 266);
	m_copyButton->setOrigin(0.5f, 0.5f);
	Utils::StylePlankButton(m_copyButton, 28);
	m_copyButton->onPress([this, lobbyId = m_apiClient.GetLobbyId()]()
		{
			m_clickSound.play();
			tgui::getBackend()->setClipboard(lobbyId);
			m_copyButton->setText("Copied!");
			m_copyClock.restart();
		});
	paper->add(m_copyButton);
}

void HostPanel::CreateControls()
{
	auto leaveButton = tgui::Button::create("Leave");
	leaveButton->setPosition(40, 34);
	leaveButton->setSize(172, 56);
	Utils::StylePlankButton(leaveButton, 23);
	leaveButton->onPress([this]()
		{
			m_clickSound.play();
			m_action = LobbyAction::Leave;
		});
	m_root->add(leaveButton);

	m_countLabel = Utils::CreateBodyLabel({ 126.0f, 116.0f }, 21, Utils::kLightText);
	m_root->add(m_countLabel);

	m_statusLabel = Utils::CreateBodyLabel({ 1665.0f, 866.0f }, 24, Utils::kLightText);
	m_root->add(m_statusLabel);

	m_startButton = tgui::Button::create("Start match");
	m_startButton->setPosition(1520, 906);
	m_startButton->setSize(290, 88);
	m_startButton->setVisible(m_hostId == m_apiClient.GetPlayerId());
	Utils::StylePlankButton(m_startButton, 30);
	m_startButton->onPress([this]()
		{
			m_clickSound.play();
			m_action = LobbyAction::Start;
		});
	m_root->add(m_startButton);
}

void HostPanel::RefreshPlayers(const std::vector<LobbyPlayer>& players)
{
	if (players.empty() || players == m_players) return;
	m_players = players;

	for (auto& seat : m_seats)
	{
		if (seat.playerId != 0u && std::ranges::count(players, seat.playerId, &LobbyPlayer::playerId) == 0)
		{
			ClearSeat(seat);
		}
	}

	std::string hostName;
	for (const auto& player : players)
	{
		if (player.playerId == m_hostId) hostName = player.username;
		if (player.playerId == m_apiClient.GetPlayerId()
			|| std::ranges::count(m_seats, player.playerId, &Seat::playerId) > 0) continue;

		const auto freeSeat = std::ranges::find(m_seats, 0u, &Seat::playerId);
		if (freeSeat != m_seats.end()) FillSeat(*freeSeat, player);
	}

	m_sky->SetLitStars(players.size());
	m_countLabel->setText(std::to_string(players.size()) + " of " + std::to_string(kMaxPlayers) + " players");

	const bool hasEnoughPlayers{ players.size() >= kMinPlayers };
	m_startButton->setEnabled(hasEnoughPlayers);
	if (m_hostId != m_apiClient.GetPlayerId())
	{
		m_statusLabel->setText("Waiting for " + Utils::TruncateText(hostName, kMaxNameLength) + " to start");
	}
	else m_statusLabel->setText(hasEnoughPlayers ? "Everyone here?" : "Waiting for players");
}

void HostPanel::FillSeat(Seat& seat, const LobbyPlayer& player)
{
	seat.playerId = player.playerId;
	seat.avatar = Utils::CreateAvatar(m_apiClient, player.playerId, kAvatarSize);
	seat.avatar->setPosition(seat.emptyPlace->getPosition());
	m_root->add(seat.avatar);

	seat.emptyPlace->setVisible(false);
	seat.nameLabel->setText(Utils::TruncateText(player.username, kMaxNameLength));
	seat.nameLabel->getRenderer()->setTextColor(Utils::kLightText);
	seat.roleLabel->setText(player.playerId == m_hostId ? "Host" : "");
}

void HostPanel::ClearSeat(Seat& seat)
{
	if (seat.avatar) m_root->remove(seat.avatar);
	seat.avatar = nullptr;
	seat.playerId = 0u;
	seat.emptyPlace->setVisible(true);
	seat.nameLabel->setText("");
	seat.roleLabel->setText("Empty seat");
}
