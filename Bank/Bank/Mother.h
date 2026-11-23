#pragma once

#include "Participant.h"

class Mother : public Participant
{
public:
	Mother(std::string name, AccountId account, Bank* bank,
		AccountId sellerAccount, bool quiet)
		: Participant(std::move(name), account, bank)
		, m_sellerAccount(sellerAccount)
		, m_quiet(quiet)
	{
	}

	void Step() override
	{
		int purchasePrice = 40;
		if (m_wallet->TryTakeMoney(purchasePrice))
		{
			m_bank->DepositMoney(m_sellerAccount, purchasePrice);
			Say(m_quiet, m_name + " makes a purchase for " + std::to_string(purchasePrice) + " rubles");
		}
	}

private:
	AccountId m_sellerAccount;
	bool m_quiet;
};