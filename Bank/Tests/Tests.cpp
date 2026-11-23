#define CATCH_CONFIG_MAIN
#include "catch.hpp"

#include "../Bank/Bank.cpp"
#include "../Bank/Bank.h"
#include <thread>
#include <vector>

TEST_CASE("Bank: constructor rejects negative cash")
{
	CHECK_THROWS_AS(Bank(-1), std::out_of_range);
	CHECK_THROWS_AS(Bank(-1000), std::out_of_range);
}

TEST_CASE("Bank: constructor accepts zero and positive cash")
{
	CHECK_NOTHROW(Bank(0));
	CHECK_NOTHROW(Bank(1000));

	Bank b(500);
	CHECK(b.GetCash() == 500);
}

TEST_CASE("Bank: OpenAccount creates account with zero balance")
{
	Bank b(1000);

	AccountId id1 = b.OpenAccount();
	AccountId id2 = b.OpenAccount();

	CHECK(id1 != id2);
	CHECK(b.GetAccountBalance(id1) == 0);
	CHECK(b.GetAccountBalance(id2) == 0);
	CHECK(b.GetCash() == 1000);
}

TEST_CASE("Bank: DepositMoney moves cash to account")
{
	Bank b(1000);
	AccountId id = b.OpenAccount();

	b.DepositMoney(id, 300);

	CHECK(b.GetAccountBalance(id) == 300);
	CHECK(b.GetCash() == 700);
}

TEST_CASE("Bank: DepositMoney with negative amount throws out_of_range")
{
	Bank b(1000);
	AccountId id = b.OpenAccount();

	CHECK_THROWS_AS(b.DepositMoney(id, -1), std::out_of_range);

	CHECK(b.GetAccountBalance(id) == 0);
	CHECK(b.GetCash() == 1000);
}

TEST_CASE("Bank: DepositMoney to unknown account throws BankOperationError")
{
	Bank b(1000);

	CHECK_THROWS_AS(b.DepositMoney(999, 1), BankOperationError);

	CHECK(b.GetCash() == 1000);
}

TEST_CASE("Bank: DepositMoney more than cash throws BankOperationError")
{
	Bank b(100);
	AccountId id = b.OpenAccount();

	CHECK_THROWS_AS(b.DepositMoney(id, 101), BankOperationError);

	CHECK(b.GetAccountBalance(id) == 0);
	CHECK(b.GetCash() == 100);
}

TEST_CASE("Bank: WithdrawMoney moves account to cash")
{
	Bank bank(1000);
	AccountId acc = bank.OpenAccount();
	bank.DepositMoney(acc, 500);
	CHECK(bank.GetCash() == 500);
	CHECK(bank.GetAccountBalance(acc) == 500);

	bank.WithdrawMoney(acc, 200);

	CHECK(bank.GetAccountBalance(acc) == 300);
	CHECK(bank.GetCash() == 700);
}

TEST_CASE("Bank: WithdrawMoney with negative amount throws out_of_range")
{
	Bank b(1000);
	AccountId id = b.OpenAccount();
	b.DepositMoney(id, 500);

	CHECK_THROWS_AS(b.WithdrawMoney(id, -1), std::out_of_range);

	CHECK(b.GetAccountBalance(id) == 500);
	CHECK(b.GetCash() == 500);
}

TEST_CASE("Bank: WithdrawMoney from unknown account throws BankOperationError")
{
	Bank b(1000);

	CHECK_THROWS_AS(b.WithdrawMoney(999, 1), BankOperationError);

	CHECK(b.GetCash() == 1000);
}

TEST_CASE("Bank: WithdrawMoney more than balance throws BankOperationError")
{
	Bank b(1000);
	AccountId id = b.OpenAccount();
	b.DepositMoney(id, 100);

	CHECK_THROWS_AS(b.WithdrawMoney(id, 101), BankOperationError);

	CHECK(b.GetAccountBalance(id) == 100);
	CHECK(b.GetCash() == 900);
}

TEST_CASE("Bank: TryWithdrawMoney returns true and moves money when enough")
{
	Bank b(1000);
	AccountId id = b.OpenAccount();
	b.DepositMoney(id, 500);

	bool ok = b.TryWithdrawMoney(id, 200);

	CHECK(ok == true);
	CHECK(b.GetAccountBalance(id) == 300);
	CHECK(b.GetCash() == 700);
}

TEST_CASE("Bank: TryWithdrawMoney returns false and changes nothing when not enough")
{
	Bank b(1000);
	AccountId id = b.OpenAccount();
	b.DepositMoney(id, 100);

	bool ok = b.TryWithdrawMoney(id, 101);

	CHECK(ok == false);
	CHECK(b.GetAccountBalance(id) == 100);
	CHECK(b.GetCash() == 900);
}

TEST_CASE("Bank: TryWithdrawMoney with negative amount throws out_of_range")
{
	Bank b(1000);
	AccountId id = b.OpenAccount();

	CHECK_THROWS_AS(b.TryWithdrawMoney(id, -1), std::out_of_range);

	CHECK(b.GetAccountBalance(id) == 0);
	CHECK(b.GetCash() == 1000);
}

TEST_CASE("Bank: TryWithdrawMoney from unknown account throws BankOperationError")
{
	Bank b(1000);

	CHECK_THROWS_AS(b.TryWithdrawMoney(999, 1), BankOperationError);

	CHECK(b.GetCash() == 1000);
}

TEST_CASE("Bank: CloseAccount returns balance and moves it to cash")
{
	Bank bank(1000);
	AccountId acc = bank.OpenAccount();
	bank.DepositMoney(acc, 400);
	CHECK(bank.GetCash() == 600);

	Money returned = bank.CloseAccount(acc);

	CHECK(returned == 400);
	CHECK(bank.GetCash() == 1000);
	CHECK_THROWS_AS(bank.GetAccountBalance(acc), BankOperationError);
}

TEST_CASE("Bank: CloseAccount on unknown account throws BankOperationError")
{
	Bank b(1000);

	CHECK_THROWS_AS(b.CloseAccount(999), BankOperationError);

	CHECK(b.GetCash() == 1000);
}

TEST_CASE("Bank: GetAccountBalance on unknown account throws")
{
	Bank b(1000);

	CHECK_THROWS_AS(b.GetAccountBalance(999), BankOperationError);
}

TEST_CASE("Bank: GetOperationsCount counts every successful call")
{
	Bank b(1000);
	const auto ops0 = b.GetOperationsCount();

	AccountId id = b.OpenAccount();
	b.DepositMoney(id, 100);
	b.WithdrawMoney(id, 50);
	b.TryWithdrawMoney(id, 10);
	b.GetAccountBalance(id);
	b.GetCash();
	b.CloseAccount(id);

	CHECK(b.GetOperationsCount() == ops0 + 5);
}

TEST_CASE("Bank: GetOperationsCount counts failed calls too")
{
	Bank b(1000);
	const auto ops0 = b.GetOperationsCount();

	CHECK_THROWS_AS(b.DepositMoney(999, 1), BankOperationError);
	CHECK_THROWS_AS(b.WithdrawMoney(999, 1), BankOperationError);
	CHECK_THROWS_AS(b.CloseAccount(999), BankOperationError);
	CHECK_THROWS_AS(b.DepositMoney(1, -1), std::out_of_range);

	CHECK(b.GetOperationsCount() == ops0 + 4);
}

TEST_CASE("Bank: invariant cash + accounts is preserved over simple ops")
{
	const Money initial = 1000;
	Bank b(initial);
	AccountId a1 = b.OpenAccount();
	AccountId a2 = b.OpenAccount();

	b.DepositMoney(a1, 300);
	b.DepositMoney(a2, 200);
	b.WithdrawMoney(a1, 100);

	Money total = b.GetCash()
		+ b.GetAccountBalance(a1)
		+ b.GetAccountBalance(a2);
	CHECK(total == initial);
}

TEST_CASE("Bank: 8 threads x 100000 x (Deposit+Withdraw) is race-free")
{
	const int kThreads = 8;
	const int kIters = 100'000;

	Bank bank(1'000'000);
	AccountId acc = bank.OpenAccount();
	const auto cntStart = bank.GetOperationsCount();

	const Money cash0 = bank.GetCash();
	const Money bal0 = bank.GetAccountBalance(acc);

	std::vector<std::jthread> threads;
	threads.reserve(kThreads);

	for (int i = 0; i < kThreads; ++i)
	{
		threads.emplace_back([&bank, acc] {
			for (int j = 0; j < kIters; ++j)
			{
				bank.DepositMoney(acc, 1);
				bank.WithdrawMoney(acc, 1);
			}
		});
	}
	threads.clear();

	CHECK(bank.GetCash() == cash0);
	CHECK(bank.GetAccountBalance(acc) == bal0);

	const unsigned long long expected = static_cast<unsigned long long>(kThreads * kIters * 2);
	CHECK(bank.GetOperationsCount() - cntStart == expected);
}