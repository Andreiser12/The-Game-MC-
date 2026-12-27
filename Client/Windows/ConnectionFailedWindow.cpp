module;
#include "TGUI/TGUI.hpp"
#include "TGUI/Backend/SFML-Graphics.hpp"

module ConnectionFailedWindow;

import IWindow;
import Utils;

ConnectionFailedWindow::ConnectionFailedWindow(sf::RenderWindow& window) : m_connectionFailed{ window }
{
	LoadWidgets();
}

void ConnectionFailedWindow::HandleEvent(sf::Event event)
{
	m_connectionFailed.handleEvent(event);
}

void ConnectionFailedWindow::Draw()
{
	m_connectionFailed.draw();
}

void ConnectionFailedWindow::LoadWidgets()
{
	auto background = tgui::Picture::create("assets/images/menu/loginBackground.jpg");
	background->setSize({ "100%", "100%" });
	m_connectionFailed.add(background);

	auto paper = tgui::Picture::create("assets/images/match/resultPaper.png");
	paper->setSize(500, 176);
	paper->setPosition(320, 280);
	paper->setOrigin(0.5f, 0.5f);
	m_connectionFailed.add(paper);

	m_connectionFailed.add(Utils::CreateBodyLabel({ 320.0f, 262.0f }, 25, Utils::kRedInk,
		"Couldn't connect to the server"));
	m_connectionFailed.add(Utils::CreateBodyLabel({ 320.0f, 304.0f }, 18, Utils::kInk,
		"Start the server, then open the game again."));
}
