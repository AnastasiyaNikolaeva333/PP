#pragma once

#include "Participant.h"

class Seller : public Participant
{
public:
	Seller(std::string name, AccountId account, Bank* bank,
		AccountId directorAccount, bool quiet)
		: Participant(std::move(name), account, bank)
		, m_directorAccount(directorAccount)
		, m_quiet(quiet)
	{
	}

	void Step() override
	{
		int electricityBill = 125;
		if (m_bank->TrySendMoney(m_account, m_directorAccount, electricityBill))
		{
			Say(m_quiet, m_name + " pays " + std::to_string(electricityBill) + " rubles for electricity to the director.");
		}
	}

private:
	AccountId m_directorAccount;
	bool m_quiet;
};