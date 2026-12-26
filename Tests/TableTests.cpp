#include "CppUnitTest.h"
#include <array>
#include <initializer_list>
#include <utility>
#include <vector>
#include <string_view>

import Table;
using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace TheGameTests
{
	TEST_CLASS(TableTests)
	{
	public:
		TEST_METHOD(Table_Constructor_AddsPlayers)
		{
			static const std::pair<unsigned, std::string_view> lobbyPlayers[]{
				{1u, "Alice"}, {2u, "Bob"}
			};
			Table table{ lobbyPlayers };
			Assert::IsTrue(table.HasPlayer(1u));
			Assert::IsTrue(table.HasPlayer(2u));
			Assert::AreEqual<size_t>(2, table.GetPlayers().size());
		}
		TEST_METHOD(Table_Constructor_InitialDeckCount)
		{
			static const std::pair<unsigned, std::string_view> lobbyPlayers[]{
				{1u, "Mary"}, {2u, "John"}
			};
			Table table{ lobbyPlayers };
			auto decks = table.GetAllDecks();
			Assert::AreEqual<size_t>(4, decks.size());
		}
		TEST_METHOD(Table_BackwardsTrick_AscendingExactTen)
		{
			static const std::pair<unsigned, std::string_view> lobbyPlayers[]{
				{1u, "Robert"}, {2u, "David"}
			};
			Table table{ lobbyPlayers };
			auto &deck = table.GetDeck(0);
			deck.PlaceCard(Card<uint8_t>{50});
			Assert::IsTrue(table.BackwardsTrick(0, Card<uint8_t>{40}));
		}
		TEST_METHOD(Table_BackwardsTrick_DescendingExactTen)
		{
			static const std::pair<unsigned, std::string_view> lobbyPlayers[]{
				{1u, "James"}, {2u, "Liam"}
			};
			Table table{ lobbyPlayers };
			auto& deck = table.GetDeck(2);
			deck.PlaceCard(Card<uint8_t>{40});
			Assert::IsTrue(table.BackwardsTrick(2, Card<uint8_t>{50}));
		}
		TEST_METHOD(Table_BackwardsTrick_InvalidDifference)
		{
			static const std::pair<unsigned, std::string_view> lobbyPlayers[]{
				{1u, "Noah"}, {2u, "Oliver"}
			};
			Table table{ lobbyPlayers };
			auto& deck = table.GetDeck(0);
			deck.PlaceCard(Card<uint8_t>{50});
			Assert::IsFalse(table.BackwardsTrick(0, Card<uint8_t>{45}));
		}
		TEST_METHOD(Table_CanPlaceCard_AscendingAcceptsHigher)
		{
			static const std::pair<unsigned, std::string_view> lobbyPlayers[]{
				{1u, "Michael"}, {2u, "Jennifer"}
			};
			Table table{ lobbyPlayers };
			unsigned playerId = table.GetCurrentPlayerId();
			SetHand(table, playerId, { 40 });
			auto& deck = table.GetDeck(0);
			deck.PlaceCard(Card<uint8_t>{30});
			Assert::IsTrue(table.CanPlaceCard(playerId, 0, Card<uint8_t>{40}));
		}
		TEST_METHOD(Table_CanPlaceCard_AscendingRejectsLower)
		{
			static const std::pair<unsigned, std::string_view> lobbyPlayers[]{
				{1u, "Elizabeth"}, {2u, "Linda"}
			};
			Table table{ lobbyPlayers };
			unsigned playerId = table.GetCurrentPlayerId();
			SetHand(table, playerId, { 25 });
			auto& deck = table.GetDeck(0);
			deck.PlaceCard(Card<uint8_t>{30});
			Assert::IsFalse(table.CanPlaceCard(playerId, 0, Card<uint8_t>{25}));
		}
		TEST_METHOD(Table_HasPlayer_Existing)
		{
			static const std::pair<unsigned, std::string_view> lobbyPlayers[]{
				{1u, "Mary"}, {2u, "Emma"}
			};
			Table table{ lobbyPlayers };
			Assert::IsTrue(table.HasPlayer(1u));
			Assert::IsTrue(table.HasPlayer(2u));
		}
		TEST_METHOD(Table_HasPlayer_NonExisting)
		{
			static const std::pair<unsigned, std::string_view> lobbyPlayers[]{
				{1u, "Olivia"}, {2u, "Amelia"}
			};
			Table table{ lobbyPlayers };
			Assert::IsFalse(table.HasPlayer(999u));
			Assert::IsFalse(table.HasPlayer(550u));
		}
		TEST_METHOD(Table_LoseCondition_UsesBackwardsTrickBetweenCards)
		{
			static const std::pair<unsigned, std::string_view> lobbyPlayers[]{
				{1u, "Emma"}, {2u, "Lucas"}
			};
			Table table{ lobbyPlayers };
			const unsigned currentId{ table.GetCurrentPlayerId() };
			SetHand(table, currentId, { 30, 35 });
			PlaceTopCards(table, { 40, 99, 2, 2 });
			Assert::IsFalse(table.CheckLoseCondition());
		}
		TEST_METHOD(Table_LoseCondition_NoValidMoves)
		{
			static const std::pair<unsigned, std::string_view> lobbyPlayers[]{
				{1u, "Emma"}, {2u, "Lucas"}
			};
			Table table{ lobbyPlayers };
			SetHand(table, table.GetCurrentPlayerId(), { 31, 35 });
			PlaceTopCards(table, { 40, 99, 2, 2 });
			Assert::IsTrue(table.CheckLoseCondition());
		}
		TEST_METHOD(Table_EndTurn_SkipsPlayersWithoutCards)
		{
			static const std::pair<unsigned, std::string_view> lobbyPlayers[]{
				{1u, "Emma"}, {2u, "Lucas"}, {3u, "Ava"}
			};
			Table table{ lobbyPlayers };
			while (!table.IsPileEmpty()) const_cast<Pile&>(table.GetPile()).pop();

			const unsigned firstId{ table.GetCurrentPlayerId() };
			table.AdvanceTurn();
			const unsigned secondId{ table.GetCurrentPlayerId() };
			table.AdvanceTurn();
			const unsigned thirdId{ table.GetCurrentPlayerId() };
			table.AdvanceTurn();

			SetHand(table, secondId, {});
			table.GetPlayer(firstId).IncrementCardsPlaced();
			table.EndTurn(firstId);
			Assert::AreEqual(thirdId, table.GetCurrentPlayerId());
		}
		TEST_METHOD(Table_MinRequiredCards_LimitedByHand)
		{
			static const std::pair<unsigned, std::string_view> lobbyPlayers[]{
				{1u, "Emma"}, {2u, "Lucas"}
			};
			Table table{ lobbyPlayers };
			SetHand(table, 1u, { 50 });
			Assert::AreEqual<uint8_t>(1, table.GetMinRequiredCards(table.GetPlayer(1u)));
			Assert::AreEqual<uint8_t>(2, table.GetMinRequiredCards(table.GetPlayer(2u)));
		}
		TEST_METHOD(Table_WinCondition_NoCardsLeft)
		{
			static const std::pair<unsigned, std::string_view> lobbyPlayers[]{
				{1u, "Emma"}, {2u, "Lucas"}
			};
			Table table{ lobbyPlayers };
			while (!table.IsPileEmpty()) const_cast<Pile&>(table.GetPile()).pop();
			SetHand(table, 1u, {});
			Assert::IsFalse(table.CheckWinCondition());
			SetHand(table, 2u, {});
			Assert::IsTrue(table.CheckWinCondition());
			Assert::IsFalse(table.CheckLoseCondition());
		}

	private:
		static void SetHand(Table& table, unsigned playerId, std::initializer_list<uint8_t> cards)
		{
			auto& player = table.GetPlayer(playerId);
			std::vector<uint8_t> oldCards;
			for (const auto& card : player.GetCards()) oldCards.emplace_back(card.GetId());
			for (uint8_t cardId : oldCards) player.RemoveCard(cardId);
			for (uint8_t cardId : cards) player.AddCard(Card<uint8_t>{ cardId });
		}

		static void PlaceTopCards(Table& table, const std::array<uint8_t, 4>& topCards)
		{
			for (uint8_t deckId = 0; deckId < topCards.size(); ++deckId)
			{
				table.PlaceCardOnDeck(deckId, Card<uint8_t>{ topCards[deckId] });
			}
		}
	};
}
