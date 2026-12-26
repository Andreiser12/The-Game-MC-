find_package(cpr CONFIG REQUIRED)
find_package(Crow CONFIG REQUIRED)
find_package(SFML 3 CONFIG REQUIRED COMPONENTS Graphics Audio)
find_package(TGUI CONFIG REQUIRED)
find_path(STB_INCLUDE_DIR stb_image.h REQUIRED)

add_executable(Client WIN32
	main.cpp
	Network/ApiClient.cpp
	Panels/GamePanel.cpp
	Panels/HostPanel.cpp
	Panels/Utils.cpp
	Widgets/CardWidget.cpp
	Widgets/DeckWidget.cpp
	Widgets/PileWidget.cpp
	Windows/ConnectionFailedWindow.cpp
	Windows/LoginWindow.cpp
	Windows/MainMenuWindow.cpp
	Windows/RegisterWindow.cpp
	Resources/Client.rc
)

target_sources(Client
	PRIVATE FILE_SET CXX_MODULES FILES
		Network/ApiClient.cppm
		Network/UserProfile.cppm
		Panels/GamePanel.cppm
		Panels/HostPanel.cppm
		Panels/SettingsState.cppm
		Panels/Utils.cppm
		Widgets/CardWidget.cppm
		Widgets/DeckWidget.cppm
		Widgets/PileWidget.cppm
		Windows/ConnectionFailedWindow.cppm
		Windows/IWindow.cppm
		Windows/LoginWindow.cppm
		Windows/MainMenuWindow.cppm
		Windows/RegisterWindow.cppm
)

set_target_properties(Client PROPERTIES OUTPUT_NAME TheGame)
target_include_directories(Client PRIVATE ${STB_INCLUDE_DIR})
target_link_libraries(Client PRIVATE cpr::cpr Crow::Crow SFML::Graphics SFML::Audio TGUI::TGUI)

add_custom_command(TARGET Client POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
		${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:Client>/assets
)
