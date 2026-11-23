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
		int electricityBill = 405;
		if (m_bank->TryWithdrawMoney(m_account, 1))
		{
			m_bank->DepositMoney(m_directorAccount, 1);
			Say(m_quiet, m_name + " pays " + std::to_string(electricityBill) + " rubles for electricity to the director.");
		}
	}

private:
	AccountId m_directorAccount;
	bool m_quiet;
};