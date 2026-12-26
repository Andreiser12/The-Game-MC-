set(SERVER_DIR ${PROJECT_SOURCE_DIR}/Server)
set(UNIT_TEST_DIR ${CMAKE_GENERATOR_INSTANCE}/VC/Auxiliary/VS/UnitTest)
find_program(VSTEST vstest.console REQUIRED
	PATHS ${CMAKE_GENERATOR_INSTANCE}/Common7/IDE/CommonExtensions/Microsoft/TestWindow
)

add_library(Tests SHARED
	AssistantAITests.cpp
	CardTests.cpp
	DeckTests.cpp
	LobbyTests.cpp
	PlayerTests.cpp
	SessionManagerTests.cpp
	TableTests.cpp
	${SERVER_DIR}/Game/Card.cpp
	${SERVER_DIR}/Game/Deck.cpp
	${SERVER_DIR}/Game/Player.cpp
	${SERVER_DIR}/Game/Table.cpp
	${SERVER_DIR}/Lobby/Lobby.cpp
	${SERVER_DIR}/Session/SessionManager.cpp
)

target_sources(Tests
	PRIVATE FILE_SET CXX_MODULES BASE_DIRS ${SERVER_DIR} FILES
		${SERVER_DIR}/Game/Card.cppm
		${SERVER_DIR}/Game/Deck.cppm
		${SERVER_DIR}/Game/Player.cppm
		${SERVER_DIR}/Game/Table.cppm
		${SERVER_DIR}/Lobby/ChatFilter.cppm
		${SERVER_DIR}/Lobby/Lobby.cppm
		${SERVER_DIR}/Session/SessionManager.cppm
)

target_include_directories(Tests PRIVATE ${UNIT_TEST_DIR}/include)
target_link_directories(Tests PRIVATE ${UNIT_TEST_DIR}/lib/x64)
target_link_libraries(Tests PRIVATE AssistantAI)

add_test(NAME Tests COMMAND ${VSTEST} $<TARGET_FILE:Tests>)
