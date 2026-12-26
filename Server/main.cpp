#include <crow.h>
#include <iostream>

import Table;
import DatabaseManager;
import LobbyRoutes;
import LobbyManager;
import AuthenticationRoutes;

static inline constexpr uint16_t SERVER_PORT{ 18080 };

int main()
{
	try
	{
		DatabaseManager database{ "gameDB.db" };

		crow::SimpleApp app;
		LobbyRoutes lobbyRoutes(LobbyManager::Instance(), database);
		lobbyRoutes.Register(app);
		AuthenticationRoutes auth(database);
		auth.Register(app);
		auth.Login(app);
		auth.Logout(app);
		auth.Users(app);
		auth.Profile(app);
		auth.DeleteAccount(app);
		auth.GetAvatar(app);
		auth.UpdateAvatar(app);
		app.port(SERVER_PORT).multithreaded().run();
	}
	catch (const std::exception& error)
	{
		std::cerr << "Server error: " << error.what() << '\n';
		return 1;
	}
	return 0;
}
