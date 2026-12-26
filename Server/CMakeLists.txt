find_package(Crow CONFIG REQUIRED)
find_package(SqliteOrm CONFIG REQUIRED)

add_executable(Server
	Database/DatabaseManager.cpp
	Game/Card.cpp
	Game/Deck.cpp
	Game/Player.cpp
	Game/Table.cpp
	Lobby/Lobby.cpp
	Lobby/LobbyManager.cpp
	main.cpp
	Routes/AuthenticationRoutes.cpp
	Routes/LobbyRoutes.cpp
	Session/SessionManager.cpp
)

target_sources(Server
	PRIVATE FILE_SET CXX_MODULES FILES
		Database/DatabaseManager.cppm
		Database/DatabaseStructures.cppm
		Game/Card.cppm
		Game/Deck.cppm
		Game/Player.cppm
		Game/Table.cppm
		Lobby/ChatFilter.cppm
		Lobby/Lobby.cppm
		Lobby/LobbyManager.cppm
		Routes/AuthenticationRoutes.cppm
		Routes/LobbyRoutes.cppm
		Session/SessionManager.cppm
)

target_compile_definitions(Server PRIVATE _SILENCE_CXX17_CODECVT_HEADER_DEPRECATION_WARNING)
target_link_libraries(Server PRIVATE AssistantAI Crow::Crow sqlite_orm::sqlite_orm)

add_custom_command(TARGET Server POST_BUILD
	COMMAND ${CMAKE_COMMAND} -E copy_if_different
		${CMAKE_CURRENT_SOURCE_DIR}/avatars/default.png $<TARGET_FILE_DIR:Server>/avatars/default.png
)
