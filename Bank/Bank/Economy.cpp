#include "Economy.h"

#include <chrono>
#include <iostream>
#include <thread>

#include "participants/Child.h"
#include "participants/Director.h"
#include "participants/Father.h"
#include "participants/Mother.h"
#include "participants/Seller.h"

extern std::atomic<bool> g_stop;

Economy::Economy(Money initialAmount, bool quiet)
	: m_bank(initialAmount)
	, m_quiet(quiet)
	, m_initialAmount(initialAmount)
{
	MakeParticipants();
}

void Economy::MakeParticipants()
{
	m_participants.clear();

	AccountId directorAcc = m_bank.OpenAccount();
	AccountId fatherAcc = m_bank.OpenAccount();
	AccountId motherAcc = m_bank.OpenAccount();
	AccountId sonAcc = m_bank.OpenAccount();
	AccountId daughterAcc = m_bank.OpenAccount();
	AccountId sellerAcc = m_bank.OpenAccount();

	std::unique_ptr<Director> director = std::make_unique<Director>(
		"Director", directorAcc, &m_bank,
		fatherAcc, m_quiet);
	std::unique_ptr<Mother> mother = std::make_unique<Mother>(
		"Mother", motherAcc, &m_bank,
		sellerAcc, m_quiet);
	std::unique_ptr<Child> son = std::make_unique<Child>(
		"Son", sonAcc, &m_bank,
		sellerAcc, m_quiet);
	std::unique_ptr<Child> daughter = std::make_unique<Child>(
		"Daughter", daughterAcc, &m_bank,
		sellerAcc, m_quiet);
	std::unique_ptr<Seller> seller = std::make_unique<Seller>(
		"Seller", sellerAcc, &m_bank,
		directorAcc, m_quiet);
	std::unique_ptr<Father> father = std::make_unique<Father>(
		"Father", fatherAcc, &m_bank, directorAcc,
		mother->GetWallet(),
		son->GetWallet(),
		daughter->GetWallet(),
		m_quiet);

	m_participants.push_back(std::move(director));
	m_participants.push_back(std::move(father));
	m_participants.push_back(std::move(mother));
	m_participants.push_back(std::move(son));
	m_participants.push_back(std::move(daughter));
	m_participants.push_back(std::move(seller));

	DistributeCash();
}

void Economy::DistributeCash()
{
	Money cash = m_bank.GetCash();
	if (cash <= 0)
	{
		return;
	}
	Money toDirector = cash * 75 / 100;
	Money toFather = cash - toDirector;

	auto moveCashToWallet = [this](AccountId acc, Wallet* wallet, Money amount) {
		if (amount <= 0)
		{
			return;
		}
		m_bank.DepositMoney(acc, amount);
		m_bank.WithdrawMoney(acc, amount);
		wallet->Put(amount);
	};

	moveCashToWallet(m_participants[0]->GetAccount(),
		m_participants[0]->GetWallet(), toDirector);

	moveCashToWallet(m_participants[1]->GetAccount(),
		m_participants[1]->GetWallet(), toFather);
}

void Economy::RunSingle(int seconds)
{
	auto t0 = std::chrono::steady_clock::now();
	const auto deadline = t0 + std::chrono::seconds(seconds);

	while (!g_stop.load(std::memory_order_relaxed))
	{
		if (std::chrono::steady_clock::now() >= deadline)
		{
			break;
		}
		for (auto& p : m_participants)
		{
			p->Step();
		}
	}
	m_executionTime = std::chrono::duration<double>(
		std::chrono::steady_clock::now() - t0)
						  .count();
}

void Economy::RunParallel(int seconds)
{
	auto t0 = std::chrono::steady_clock::now();
	const auto deadline = t0 + std::chrono::seconds(seconds);

	std::vector<std::jthread> threads;
	threads.reserve(m_participants.size());

	for (auto& p : m_participants)
	{
		threads.emplace_back([&p, deadline] {
			while (!g_stop.load(std::memory_order_relaxed))
			{
				if (std::chrono::steady_clock::now() >= deadline)
				{
					break;
				}
				p->Step();
			}
		});
	}
	threads.clear();

	m_executionTime = std::chrono::duration<double>(
		std::chrono::steady_clock::now() - t0)
						  .count();
}

void Economy::CheckInvariants() const
{
	Money walletsSum = 0;
	for (const auto& p : m_participants)
	{
		walletsSum += p->GetWallet()->GetBalance();
	}

	Money cash = m_bank.GetCash();
	if (walletsSum != cash)
	{
		std::cout << "ERROR: Invariant broken: sum(wallets)=" << walletsSum
				  << " != cash=" << cash << "\n";
	}

	Money accountsSum = 0;
	for (const auto& p : m_participants)
	{
		accountsSum += m_bank.GetAccountBalance(p->GetAccount());
	}

	if (cash + accountsSum != m_initialAmount)
	{
		std::cout << "ERROR: Invariant broken: cash+accounts=" << (cash + accountsSum)
				  << " != initial=" << m_initialAmount << "\n";
	}
	else
	{
		std::cout << "Invariants OK: total=" << m_initialAmount
				  << ", cash=" << cash
				  << ", sumAccounts=" << accountsSum << "\n";
	}
}

unsigned long long Economy::GetOperationsCount() const
{
	return m_bank.GetOperationsCount();
}

double Economy::GetExecutionTime() const
{
	return m_executionTime;
}