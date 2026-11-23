#pragma once

#include "Bank.h"
#include <mutex>

class Wallet
{
public:
	explicit Wallet(Money initial = 0);

	Money GetBalance() const;
	bool TryTakeMoney(Money amount);
	void Put(Money amount);

private:
	mutable std::mutex m_mutex;
	Money m_balance;
};