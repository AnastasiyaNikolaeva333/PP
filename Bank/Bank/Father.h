#pragma once

#include "Participant.h"

class Father : public Participant
{
public:
	Father(std::string name, AccountId account, Bank* bank,
		AccountId directorAccount, Wallet* motherWallet, Wallet* sonWallet,
		Wallet* daughterWallet, bool quiet)
		: Participant(std::move(name), account, bank)
		, m_directorAccount(directorAccount)
		, m_motherWallet(motherWallet)
		, m_sonWallet(sonWallet)
		, m_daughterWallet(daughterWallet)
		, m_quiet(quiet)
	{
	}

	void Step() override
	{
		int partSalary = 100;
		if (m_bank->TryWithdrawMoney(m_account, partSalary))
		{
			m_wallet->Put(partSalary);
		}

		int electricityBill = 25;
		if (m_wallet->TryTakeMoney(electricityBill))
		{
			m_bank->DepositMoney(m_directorAccount, electricityBill);
			Say(m_quiet, m_name + " pays " + std::to_string(electricityBill) + " rubles for electricity to the director.");
		}

		int remainingMoney = 75;
		if (m_wallet->TryTakeMoney(remainingMoney))
		{
			int moneyMother = remainingMoney / 3 * 2;
			int moneyChild = (remainingMoney - moneyMother) / 2;
			int moneySon = remainingMoney - moneyMother - moneyChild;
			int moneyDaughter = moneyChild;
			m_motherWallet->Put(moneyMother);
			m_sonWallet->Put(moneySon);
			m_daughterWallet->Put(moneyDaughter);
			Say(m_quiet, m_name + " transferred " + std::to_string(moneyMother) + " rubles to his wife");
			Say(m_quiet, m_name + " transferred " + std::to_string(moneySon) + " rubles to his son");
			Say(m_quiet, m_name + " transferred " + std::to_string(moneySon) + " rubles to his daughter");
		}
	}

private:
	AccountId m_directorAccount;
	Wallet* m_motherWallet;
	Wallet* m_sonWallet;
	Wallet* m_daughterWallet;
	bool m_quiet;
};