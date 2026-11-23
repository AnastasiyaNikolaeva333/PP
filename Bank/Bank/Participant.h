#pragma once

#include "Bank.h"
#include "Wallet.h"
#include <iostream>
#include <string>
#include <syncstream>

class Participant
{
public:
	Participant(std::string name, AccountId account, Bank* bank)
		: m_name(std::move(name))
		, m_account(account)
		, m_wallet(std::make_unique<Wallet>(0))
		, m_bank(bank)
	{
	}

	virtual ~Participant() = default;
	virtual void Step() = 0;

	const std::string& GetName() const { return m_name; }
	AccountId GetAccount() const { return m_account; }
	Wallet* GetWallet() const { return m_wallet.get(); }

protected:
	static void Say(bool quiet, const std::string& msg)
	{
		if (!quiet)
		{
			std::osyncstream(std::cout) << msg << "\n";
		}
	}

	std::string m_name;
	AccountId m_account;
	std::unique_ptr<Wallet> m_wallet;
	Bank* m_bank;
};