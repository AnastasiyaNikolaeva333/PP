#include "Bank.h"

Bank::Bank(Money cash)
	: m_cash(cash)
{
	if (cash < 0)
	{
		throw std::out_of_range("Cash in circulation cannot be negative.");
	}
}

AccountId Bank::OpenAccount()
{
	std::lock_guard<std::mutex> lock(m_mutex);
	m_countOperations.fetch_add(1);
	AccountId id = m_nextId++;
	m_accounts.emplace(id, 0);
	return id;
}

Money Bank::CloseAccount(AccountId account)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	m_countOperations.fetch_add(1);
	auto it = m_accounts.find(account);
	if (it == m_accounts.end())
	{
		throw BankOperationError("The account was not found.");
	}
	Money balance = it->second;
	m_accounts.erase(it);
	m_cash += balance;
	return balance;
}

void Bank::DepositMoney(AccountId account, Money amount)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	m_countOperations.fetch_add(1);

	if (amount < 0)
	{
		throw std::out_of_range("Amount cannot be negative.");
	}
	if (amount > m_cash)
	{
		throw BankOperationError("Not enough cash in the bank.");
	}

	auto it = m_accounts.find(account);
	if (it == m_accounts.end())
	{
		throw BankOperationError("The account was not found.");
	}
	it->second += amount;
	m_cash -= amount;
}

void Bank::WithdrawMoney(AccountId account, Money amount)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	m_countOperations.fetch_add(1);

	if (amount < 0)
	{
		throw std::out_of_range("Amount cannot be negative.");
	}
	auto it = m_accounts.find(account);
	if (it == m_accounts.end())
	{
		throw BankOperationError("The account was not found.");
	}
	if (it->second < amount)
	{
		throw BankOperationError("Not enough money on the account.");
	}

	it->second -= amount;
	m_cash += amount;
}

bool Bank::TryWithdrawMoney(AccountId account, Money amount)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	m_countOperations.fetch_add(1);

	if (amount < 0)
	{
		throw std::out_of_range("Amount cannot be negative.");
	}
	auto it = m_accounts.find(account);
	if (it == m_accounts.end())
	{
		throw BankOperationError("The account was not found.");
	}
	if (it->second < amount)
	{
		return false;
	}
	it->second -= amount;
	m_cash += amount;
	return true;
}

Money Bank::GetAccountBalance(AccountId account) const
{
	std::lock_guard<std::mutex> lock(m_mutex);
	auto it = m_accounts.find(account);
	if (it == m_accounts.end())
	{
		throw BankOperationError("The account was not found.");
	}
	return it->second;
}

Money Bank::GetCash() const
{
	std::lock_guard<std::mutex> lock(m_mutex);
	return m_cash;
}

unsigned long long Bank::GetOperationsCount() const
{
	return m_countOperations.load();
}