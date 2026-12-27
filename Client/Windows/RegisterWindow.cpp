module;
#include <SFML/Graphics.hpp>
#include <TGUI/TGUI.hpp>
#include <TGUI/Backend/SFML-Graphics.hpp>

#include <string>

module RegisterWindow;

import Utils;

RegisterWindow::RegisterWindow(sf::RenderWindow& window, ApiClient& api)
	: m_register{ window }, m_apiClient{ api }, m_clickSound{ m_clickBuffer }
{
	if (m_clickBuffer.loadFromFile("assets/sounds/press_button_sound.wav"))
	{
		m_clickSound.setBuffer(m_clickBuffer);
	}
	m_register.setFont("assets/fonts/Cinzel-Regular.ttf");
	LoadWidgets();
}

void RegisterWindow::GoToLogin()
{
	m_onLoginWindow = true;
}

void RegisterWindow::Draw()
{
	m_register.draw();
}

void RegisterWindow::CheckRegister()
{
	if (const auto errorMessage = m_apiClient.Register(m_form.username->getText().toStdString()))
	{
		m_form.errorLabel->setText(errorMessage.value());
		return;
	}
	m_isRegistered = true;
}

void RegisterWindow::HandleEvent(sf::Event event)
{
	m_register.handleEvent(event);
}

void RegisterWindow::LoadWidgets()
{
	m_form = Utils::CreateUsernameForm(m_register);
	m_form.username->onReturnKeyPress([this]() { CheckRegister(); });

	auto backButton = tgui::Button::create("Back");
	backButton->setSize(170, 72);
	backButton->setPosition(120, 346);
	Utils::StylePlankButton(backButton, 24);
	backButton->onPress([this]()
		{
			m_clickSound.play();
			GoToLogin();
		});
	m_register.add(backButton);

	auto registerButton = tgui::Button::create("Register");
	registerButton->setSize(170, 72);
	registerButton->setPosition(350, 346);
	Utils::StylePlankButton(registerButton, 24);
	registerButton->onPress([this]()
		{
			m_clickSound.play();
			CheckRegister();
		});
	m_register.add(registerButton);
}

bool RegisterWindow::GetRegisteredState() const noexcept
{
	return m_isRegistered;
}
