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
	m_countOperations.fetch_add(1);
	std::unique_lock<std::shared_mutex> writeLock(m_accountMutex);
	AccountId id = m_nextId++;
	m_accounts.try_emplace(id);
	return id;
}

Money Bank::CloseAccount(AccountId account)
{
	m_countOperations.fetch_add(1);

	std::unique_lock<std::shared_mutex> writeLock(m_accountMutex);

	auto it = m_accounts.find(account);
	if (it == m_accounts.end())
	{
		throw BankOperationError("The account was not found.");
	}

	Money balance;
	{
		std::scoped_lock lock(it->second.mutex, m_cashMutex);
		balance = it->second.balance;
		m_cash += balance;
	}

	m_accounts.erase(it);
	return balance;
}

void Bank::DepositMoney(AccountId account, Money amount)
{
	m_countOperations.fetch_add(1);

	if (amount < 0)
	{
		throw std::out_of_range("Amount cannot be negative.");
	}

	std::shared_lock<std::shared_mutex> readLock(m_accountMutex);

	auto it = m_accounts.find(account);
	if (it == m_accounts.end())
	{
		throw BankOperationError("The account was not found.");
	}

	std::scoped_lock lock(it->second.mutex, m_cashMutex);

	if (amount > m_cash)
	{
		throw BankOperationError("Not enough cash in the bank.");
	}

	it->second.balance += amount;
	m_cash -= amount;
}

void Bank::WithdrawMoney(AccountId account, Money amount)
{
	m_countOperations.fetch_add(1);

	if (amount < 0)
	{
		throw std::out_of_range("Amount cannot be negative.");
	}

	std::shared_lock<std::shared_mutex> readLock(m_accountMutex);

	auto it = m_accounts.find(account);
	if (it == m_accounts.end())
	{
		throw BankOperationError("The account was not found.");
	}

	std::scoped_lock lock(it->second.mutex, m_cashMutex);

	if (it->second.balance < amount)
	{
		throw BankOperationError("Not enough money on the account.");
	}
	it->second.balance -= amount;
	m_cash += amount;
}

bool Bank::TryWithdrawMoney(AccountId account, Money amount)
{
	m_countOperations.fetch_add(1);

	if (amount < 0)
	{
		throw std::out_of_range("Amount cannot be negative.");
	}

	std::shared_lock<std::shared_mutex> readLock(m_accountMutex);

	auto it = m_accounts.find(account);
	if (it == m_accounts.end())
	{
		throw BankOperationError("The account was not found.");
	}

	std::scoped_lock lock(it->second.mutex, m_cashMutex);

	if (it->second.balance < amount)
	{
		return false;
	}

	it->second.balance -= amount;
	m_cash += amount;
	return true;
}

Money Bank::GetAccountBalance(AccountId account) const
{
	std::shared_lock<std::shared_mutex> readLock(m_accountMutex);

	auto it = m_accounts.find(account);
	if (it == m_accounts.end())
	{
		throw BankOperationError("The account was not found.");
	}

	std::lock_guard<std::mutex> lock(it->second.mutex);
	return it->second.balance;
}

Money Bank::GetCash() const
{
	std::lock_guard<std::mutex> lock(m_cashMutex);
	return m_cash;
}

unsigned long long Bank::GetOperationsCount() const
{
	return m_countOperations.load();
}

void Bank::SendMoney(AccountId from, AccountId to, Money amount)
{
	m_countOperations.fetch_add(1);
	if (amount < 0)
	{
		throw std::out_of_range("Amount cannot be negative.");
	}
	if (from == to)
	{
		throw std::invalid_argument("A translation is not possible on its own.");
	}

	std::shared_lock<std::shared_mutex> readLock(m_accountMutex);

	auto itFrom = m_accounts.find(from);
	if (itFrom == m_accounts.end())
	{
		throw BankOperationError("The sender’s account was not found.");
	}
	auto itTo = m_accounts.find(to);
	if (itTo == m_accounts.end())
	{
		throw BankOperationError("The recipient’s account was not found.");
	}

	std::scoped_lock lock(itFrom->second.mutex, itTo->second.mutex);

	Money balance = itFrom->second.balance;
	if (balance < amount)
	{
		throw BankOperationError("There isn’t enough money for the transfer.");
	}

	itFrom->second.balance -= amount;
	itTo->second.balance += amount;
}

[[nodiscard]] bool Bank::TrySendMoney(AccountId from, AccountId to, Money amount)
{
	m_countOperations.fetch_add(1);
	if (amount < 0)
	{
		throw std::out_of_range("Amount cannot be negative.");
	}
	if (from == to)
	{
		throw std::invalid_argument("A translation is not possible on its own.");
	}

	std::shared_lock<std::shared_mutex> readLock(m_accountMutex);

	auto itFrom = m_accounts.find(from);
	if (itFrom == m_accounts.end())
	{
		throw BankOperationError("The sender’s account was not found.");
	}

	auto itTo = m_accounts.find(to);
	if (itTo == m_accounts.end())
	{
		throw BankOperationError("The recipient’s account was not found.");
	}

	std::scoped_lock lock(itFrom->second.mutex, itTo->second.mutex);

	Money balance = itFrom->second.balance;
	if (balance < amount)
	{
		return false;
	}

	itFrom->second.balance -= amount;
	itTo->second.balance += amount;
	return true;
}