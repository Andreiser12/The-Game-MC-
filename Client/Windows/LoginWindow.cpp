module;
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <string>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <TGUI/TGUI.hpp>

module LoginWindow;

import IWindow;
import ApiClient;
import Utils;

LoginWindow::LoginWindow(sf::RenderWindow& window, ApiClient& api)
	: m_login{ window }, m_apiClient{ api }, m_clickSound{ m_clickBuffer }
{
	if (m_clickBuffer.loadFromFile("assets/sounds/press_button_sound.wav"))
	{
		m_clickSound.setBuffer(m_clickBuffer);
	}
	m_login.setFont("assets/fonts/Cinzel-Regular.ttf");
	LoadWidgets();
}

void LoginWindow::CheckLogin()
{
	switch (m_apiClient.Login(m_form.username->getText().toStdString()))
	{
	case LoginResult::Success:
		m_isLoggedIn = true;
		break;
	case LoginResult::UserNotFound:
		m_form.errorLabel->setText("No account with this username has been found!");
		break;
	case LoginResult::AlreadyLoggedIn:
		m_form.errorLabel->setText("You're already logged in!");
		break;
	default:
		m_form.errorLabel->setText("Server error. Please try again!");
		break;
	}
}

void LoginWindow::Draw()
{
	m_login.draw();
}

void LoginWindow::HandleEvent(sf::Event event)
{
	m_login.handleEvent(event);
}

void LoginWindow::LoadWidgets()
{
	m_form = Utils::CreateUsernameForm(m_login);
	m_form.username->onReturnKeyPress([this]() { CheckLogin(); });

	auto loginButton = tgui::Button::create("Login");
	loginButton->setSize(170, 72);
	loginButton->setPosition(120, 346);
	Utils::StylePlankButton(loginButton, 24);
	loginButton->onPress([this]()
		{
			m_clickSound.play();
			CheckLogin();
		});
	m_login.add(loginButton);

	auto registerButton = tgui::Button::create("Register");
	registerButton->setSize(170, 72);
	registerButton->setPosition(350, 346);
	Utils::StylePlankButton(registerButton, 24);
	registerButton->onPress([this]()
		{
			m_clickSound.play();
			m_isRegisteredPressed = true;
			m_onLoginWindow = false;
		});
	m_login.add(registerButton);
}

bool LoginWindow::GetLoggedState() const noexcept
{
	return m_isLoggedIn;
}

bool LoginWindow::GetRegisteredState() const noexcept
{
	return m_isRegisteredPressed;
}

bool LoginWindow::GetWindowState() const noexcept
{
	return m_onLoginWindow;
}
