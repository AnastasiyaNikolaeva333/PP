#pragma once

#include "Participant.h"

class Director : public Participant
{
public:
	Director(std::string name, AccountId account, Bank* bank,
		AccountId fatherAccount, bool quiet)
		: Participant(std::move(name), account, bank)
		, m_fatherAccount(fatherAccount)
		, m_quiet(quiet)
	{
	}

	void Step() override
	{
		int salary = 100;
		if (m_bank->TryWithdrawMoney(m_account, salary))
		{
			m_bank->DepositMoney(m_fatherAccount, 100);
			Say(m_quiet, m_name + " pays the father a salary of " + std::to_string(salary) + " rubles");
		}
	}

private:
	AccountId m_fatherAccount;
	bool m_quiet;
};