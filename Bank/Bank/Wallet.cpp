#include "Wallet.h"

#include <stdexcept>

Wallet::Wallet(Money initial)
	: m_balance(initial)
{
	if (initial < 0)
	{
		throw std::out_of_range("Wallet initial balance cannot be negative.");
	}
}

Money Wallet::GetBalance() const
{
	std::lock_guard<std::mutex> lock(m_mutex);
	return m_balance;
}

bool Wallet::TryTakeMoney(Money amount)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	if (amount < 0)
	{
		throw std::out_of_range("Amount cannot be negative.");
	}
	if (m_balance < amount)
	{
		return false;
	}
	m_balance -= amount;
	return true;
}

void Wallet::Put(Money amount)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	if (amount < 0)
	{
		throw std::out_of_range("Amount cannot be negative.");
	}
	m_balance += amount;
}