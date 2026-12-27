#include "CppUnitTest.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <optional>
#include <string>
#include <vector>

import Lobby;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace TheGameTests
{
	TEST_CLASS(LobbyTests)
	{
	public:
		TEST_METHOD(Lobby_StartGame_OnlyHostWithEnoughPlayers)
		{
			Lobby lobby{ "ABC123", 1u, "Alice" };
			Assert::IsFalse(lobby.StartGame(1u));
			Assert::IsTrue(lobby.AddPlayer(2u, "Bob"));
			Assert::IsFalse(lobby.StartGame(2u));
			Assert::IsTrue(lobby.StartGame(1u));
		}
		TEST_METHOD(Lobby_AddPlayer_RejectsSixthPlayer)
		{
			Lobby lobby{ "ABC123", 1u, "Alice" };
			for (unsigned id = 2u; id <= Lobby::kMaxPlayers; ++id)
			{
				Assert::IsTrue(lobby.AddPlayer(id, "Player" + std::to_string(id)));
			}
			Assert::IsFalse(lobby.AddPlayer(6u, "Bob"));
		}
		TEST_METHOD(Lobby_PlayCard_RejectsCardNotInHand)
		{
			Lobby lobby{ "ABC123", 1u, "Alice" };
			const unsigned currentId{ StartMatch(lobby) };
			const auto cards = lobby.GetPlayerCards(currentId).value();

			uint8_t missingCard{ 2 };
			while (std::ranges::find(cards, missingCard) != cards.end()) ++missingCard;

			Assert::IsFalse(lobby.PlayCard(currentId, missingCard, 0));
			Assert::AreEqual(cards.size(), lobby.GetPlayerCards(currentId)->size());
		}
		TEST_METHOD(Lobby_GetPlayerStates_ReportsCardsLeftInHand)
		{
			Lobby lobby{ "ABC123", 1u, "Alice" };
			const unsigned currentId{ StartMatch(lobby) };
			const auto cards = lobby.GetPlayerCards(currentId).value();
			Assert::IsTrue(lobby.PlayCard(currentId, cards.front(), 0));

			for (const auto& state : lobby.GetPlayerStates().value())
			{
				Assert::AreEqual(state.playerId == currentId ? cards.size() - 1u : cards.size(), state.cardsCount);
			}
		}
		TEST_METHOD(Lobby_PlayCard_RejectsInvalidDeck)
		{
			Lobby lobby{ "ABC123", 1u, "Alice" };
			const unsigned currentId{ StartMatch(lobby) };
			const uint8_t cardId{ lobby.GetPlayerCards(currentId)->front() };
			Assert::IsFalse(lobby.PlayCard(currentId, cardId, Lobby::kDeckCount));
		}
		TEST_METHOD(Lobby_PlayCard_RejectsPlayerOutOfTurn)
		{
			Lobby lobby{ "ABC123", 1u, "Alice" };
			const unsigned otherId{ StartMatch(lobby) == 1u ? 2u : 1u };
			const uint8_t cardId{ lobby.GetPlayerCards(otherId)->front() };
			Assert::IsFalse(lobby.PlayCard(otherId, cardId, 0));
		}
		TEST_METHOD(Lobby_EndTurn_RequiresTwoCards)
		{
			Lobby lobby{ "ABC123", 1u, "Alice" };
			const unsigned currentId{ StartMatch(lobby) };
			const auto cards = lobby.GetPlayerCards(currentId).value();

			Assert::IsFalse(lobby.EndTurn(currentId).has_value());
			Assert::IsTrue(lobby.PlayCard(currentId, cards[0], 0));
			Assert::IsFalse(lobby.EndTurn(currentId).has_value());
			Assert::IsTrue(lobby.PlayCard(currentId, cards[1], 0));

			const auto newCards = lobby.EndTurn(currentId);
			Assert::IsTrue(newCards.has_value());
			Assert::AreEqual(cards.size(), newCards->size());
			Assert::AreNotEqual(currentId, lobby.GetTurnState(currentId)->currentPlayerId);
		}
		TEST_METHOD(Lobby_ValidDecks_IncludesBackwardsTrick)
		{
			Lobby lobby{ "ABC123", 1u, "Alice" };
			const unsigned currentId{ StartMatch(lobby) };
			const uint8_t cardId{ lobby.GetPlayerCards(currentId)->back() };
			Assert::IsTrue(lobby.PlayCard(currentId, cardId, 0));

			Assert::IsTrue(lobby.GetValidDecks(cardId - 10)->at(0));
			Assert::IsFalse(lobby.GetValidDecks(cardId - 9)->at(0));
		}
		TEST_METHOD(Lobby_RemoveMatchPlayer_EndsMatchWithoutEnoughPlayers)
		{
			Lobby lobby{ "ABC123", 1u, "Alice" };
			StartMatch(lobby);
			Assert::IsTrue(lobby.RemoveMatchPlayer(2u) == RemoveResult::Removed);
			Assert::IsTrue(lobby.GetGameResult() == GameResult::NotEnoughPlayers);
			Assert::IsFalse(lobby.IsAbandoned());
			Assert::IsTrue(lobby.RemoveMatchPlayer(1u) == RemoveResult::Removed);
			Assert::IsTrue(lobby.IsAbandoned());
		}
		TEST_METHOD(Lobby_AICards_WinOrLoseEveryMatch)
		{
			for (int match = 0; match < 20; ++match)
			{
				Lobby lobby{ "ABC123", 1u, "Alice" };
				unsigned currentId{ StartMatch(lobby) };

				while (lobby.GetGameResult() == GameResult::Ongoing)
				{
					currentId = lobby.GetTurnState(currentId)->currentPlayerId;
					const auto turnState = lobby.GetEndTurnState(currentId);
					const uint8_t cardsRequired = turnState->minRequiredCards - turnState->cardsPlaced;
					const auto moves = lobby.GetAICards(currentId, cardsRequired);
					Assert::IsTrue(moves.has_value());

					for (const auto& [cardId, deckId] : moves.value())
					{
						Assert::IsTrue(lobby.PlayCard(currentId, cardId, deckId));
					}
					if (lobby.GetGameResult() == GameResult::Ongoing)
					{
						Assert::IsTrue(lobby.EndTurn(currentId).has_value());
					}
				}
			}
		}

	private:
		static unsigned StartMatch(Lobby& lobby)
		{
			Assert::IsTrue(lobby.AddPlayer(2u, "Bob"));
			Assert::IsTrue(lobby.StartGame(1u));
			return lobby.GetTurnState(1u)->currentPlayerId;
		}
	};
}
