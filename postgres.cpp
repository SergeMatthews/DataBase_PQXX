#include <iostream>
#include <pqxx/pqxx>
#include <vector>
#include <string>

struct Client
{
	unsigned int id;
	std::string firstName;
	std::string lastName;
	std::string email;
	std::vector<std::string> phoneNumbers;
};

class ClientsDB
{	
public:
	ClientsDB(const std::string& str);
	~ClientsDB(){}
	void AddClient(const std::string& firstName, const std::string& lastName, const std::string& email);
	void AddClient(const std::string& firstName, const std::string& lastName, const std::string& email, const std::string& phoneNumber);
	void AddClient(const std::string& firstName, const std::string& lastName, const std::string& email,\
						const std::string& phoneNumber1, const std::string& phoneNumber2);
	void AddPhoneNumber(const std::string& phoneNumber, const std::string& firstName, const std::string& lastName, const std::string& email);
	void AddPhoneNumber(const std::string& phoneNumber, unsigned int id);
	void ChangeClientFirstName(const std::string& firstName, const std::string& lastName, const std::string& email, \
									const std::string& newFirstName);
	void ChangeClientFirstName(unsigned int id, const std::string& newFirstNanme);
	void ChangeClientLastName(const std::string& firstName, const std::string& lastName, const std::string& email, \
									const std::string& newLastName);
	void ChangeClientLastName(unsigned int id, const std::string& newLastNanme);
	void ChangeClientEmail(const std::string& firstName, const std::string& lastName, const std::string& email, \
									const std::string& newEmail);
	void ChangeClientEmail(unsigned int id, const std::string& newEmail);
	void DeletePhoneNumber(const std::string& phoneNumber);
	void DeleteClient(const std::string& firstName, const std::string& lastName, const std::string& email);
	void DeleteClient(unsigned int id);
	std::vector<Client>SearchByFirstName(const std::string& firstName);
	std::vector<Client>SearchByLastName(const std::string& lastName);
	std::vector<Client>SearchByEMail(const std::string& email);
	std::vector<Client> SearchByPhone(const std::string& phoneNumber);
	Client SearchById(unsigned int id);
	void PrintClient(Client& cl);
private:
	std::vector<Client> SearchBy(const std::string& param, const std::string& value);
	unsigned int SearchIdByPhone(const std::string& phoneNumber);
	void AddClientOnly(const std::string& firstName, const std::string& lastName, const std::string& email);
private:
	 pqxx::connection con; 
};

int main()
{
	setlocale(LC_ALL, "RU");

	std::string login;
	std::cout << "Введите логин: ";
	std::cin >> login;

	std::string password;
	std::cout << "Введите пароль: ";
	std::cin >> password;
		
	std::string connectString = "host=localhost port=5432 dbname=clientsDB user=" + login + " password=" + password;

	try 
	{
		
		ClientsDB base(connectString);
		base.AddClient("Ivan", "Ivanov", "ivanov@mail.ru");
		base.AddClient("Petr", "Petrov", "petrov@gmail.ru", "8-974-645-64-11");
		base.AddClient("Ignat", "Ignatov", "ig@mail.ru", "8-595-454-44-32", "8-742-898-78-98");
		base.AddClient("Ivan", "Petrov", "ip@yahoo.com");
		base.AddClient("Vasilii", "Vasiliev", "vas@bk.ru");
		base.AddPhoneNumber("8-777-955-11-35", "Ivan", "Petrov", "ip@yahoo.com");
		base.AddPhoneNumber("8-777-955-11-36", "Ivan", "Petrov", "ip@yahoo.com");

		std::vector<Client> ivans = base.SearchByFirstName("Ivan");
		for (auto& cl : ivans)
			base.PrintClient(cl);
		std::cout << "------" << std::endl;
		
		std::vector<Client> petrovs = base.SearchByLastName("Petrov");
		for (auto& cl : petrovs)
			base.PrintClient(cl);
		std::cout << "------" << std::endl;

		std::vector<Client> byNum = base.SearchByPhone("8-595-454-44-32");
		for (auto& cl : byNum)
			base.PrintClient(cl);
		std::cout << "------" << std::endl;
	}
	catch (pqxx::sql_error& e)
	{
		std::cerr << e.what() << std::endl;
	}

	return EXIT_SUCCESS;
}

ClientsDB::ClientsDB(const std::string& str) : con(str)
{
	pqxx::work tx{ con };
	tx.exec
	(
		"CREATE TABLE IF NOT EXISTS client\
		 (\
			clientId SERIAL PRIMARY KEY,\
			firstName VARCHAR(60) NOT NULL,\
			lastName VARCHAR(60) NOT NULL,\
			email VARCHAR(100) NOT NULL UNIQUE\
		 )"
	);
	tx.exec
	(
		"CREATE TABLE IF NOT EXISTS phone\
		 (\
			phoneId SERIAL PRIMARY KEY,\
			phoneNumber VARCHAR(20) UNIQUE,\
			client_id INTEGER NOT NULL REFERENCES client(clientId)\
		 )"
	);
	tx.commit();
}

void ClientsDB::AddClientOnly(const std::string& firstName, const std::string& lastName, const std::string& email)
{
	pqxx::work tx(con);
	std::string insertSTR = "insert into client (firstname, lastname, email) values(\'" + tx.esc(firstName) + \
		"\', \'" + tx.esc(lastName) + "\', \'" + tx.esc(email) + "\');";
	tx.exec(insertSTR);
	tx.commit();
}

void ClientsDB::AddClient(const std::string& firstName, const std::string& lastName, const std::string& email)
{	
	AddClientOnly(firstName, lastName, email);
}

void ClientsDB::AddClient(const std::string& firstName, const std::string& lastName, const std::string& email, const std::string& phoneNumber)
{
	AddClientOnly(firstName, lastName, email);
	AddPhoneNumber(phoneNumber, firstName, lastName, email);
}

void ClientsDB::AddClient(const std::string& firstName, const std::string& lastName, const std::string& email, \
					const std::string& phoneNumber1, const std::string& phoneNumber2)
{
	AddClientOnly(firstName, lastName, email);
	AddPhoneNumber(phoneNumber1, firstName, lastName, email);
	AddPhoneNumber(phoneNumber2, firstName, lastName, email);
}

void ClientsDB::AddPhoneNumber(const std::string& phoneNumber,const std::string& firstName, \
						const std::string& lastName, const std::string& email)
{
	pqxx::work tx{ con };
	std::string insertSTR = "INSERT INTO phone(phoneNumber, client_id) VALUES (\'" + tx.esc(phoneNumber) + "\', (SELECT clientId FROM client \
						WHERE firstName = \'" + firstName + "\' AND lastName = \'" + lastName +\
						"\' AND email = \'" + email + "\'));";
	tx.exec(insertSTR);
	tx.commit();
}

void ClientsDB::AddPhoneNumber(const std::string& phoneNumber, unsigned int id)
{
	pqxx::work tx{ con };
	std::string insertSTR = "INSERT INTO phone(phoneNumber, client_id) VALUES (\'" + tx.esc(phoneNumber) + \
									"\', " + tx.esc(std::to_string(id)) + ");";
	tx.exec(insertSTR);
	tx.commit();
}

void ClientsDB::ChangeClientFirstName(const std::string& firstName, const std::string& lastName, const std::string& email,\
									const std::string& newFirstName)
{
	pqxx::work tx{ con };
	unsigned int id = tx.query_value<unsigned int>("SELECT clientId FROM client\
													 WHERE firstName = \'" + firstName + "\' AND lastName = \'" + lastName \
													+ "\' AND email = \'" + email + "\';");

	tx.exec
	(
		"UPDATE client\
		SET firstName = \'" + tx.esc(newFirstName) + \
		"\' WHERE clientId = " + std::to_string(id) + ";"
	);
	tx.commit();
}

void ClientsDB::ChangeClientFirstName(unsigned int id, const std::string& newFirstName)
{
	pqxx::work tx{ con };
	tx.exec
	(
		"UPDATE client\
		SET lastName = \'" + tx.esc(newFirstName) + \
		"\'WHERE clientId = " + std::to_string(id) + ";"
	);
	tx.commit();
}

void ClientsDB::ChangeClientLastName(const std::string& firstName, const std::string& lastName, const std::string& email, \
										const std::string& newLastName)
{
	pqxx::work tx{ con };
	unsigned int id = tx.query_value<unsigned int>("SELECT clientId FROM client\
													 WHERE firstName = \'" + firstName + "\' AND lastName = \'" + lastName \
														+ "\' AND email = \'" + email + "\';");
	tx.exec
	(
		"UPDATE client\
		SET lastName = \'" + tx.esc(newLastName) + \
		"\'WHERE clientId = " + std::to_string(id) + ";"
	);
	tx.commit();
}

void ClientsDB::ChangeClientLastName(unsigned int id, const std::string& newLastName)
{
	pqxx::work tx{ con };
	tx.exec
	(
		"UPDATE client\
		SET lastName = \'" + tx.esc(newLastName) + \
		"\'WHERE clientId = " + std::to_string(id) + ";"
	);
	tx.commit();
}

void ClientsDB::ChangeClientEmail(const std::string& firstName, const std::string& lastName, const std::string& email, \
										const std::string& newEmail)
{
	pqxx::work tx{ con };
	unsigned int id = tx.query_value<unsigned int>("SELECT clientId FROM client\
													 WHERE firstName = \'" + firstName + "\' AND lastName = \'" + lastName \
													+ "\' AND email = \'" + email + "\';");
	tx.exec
	(
		"UPDATE client\
		SET email = \'" + tx.esc(newEmail) + \
		"\' WHERE clientId = " + std::to_string(id) + ";"
	);
	tx.commit();
}

void ClientsDB::ChangeClientEmail(unsigned int id, const std::string& newEmail)
{
	pqxx::work tx{ con };
	tx.exec
	(
		"UPDATE client\
		SET email = \'" + tx.esc(newEmail) + \
		"\' WHERE clientId = " + std::to_string(id) + ";"
	);
	tx.commit();

}

void ClientsDB::DeletePhoneNumber(const std::string& phoneNumber)
{
	pqxx::work tx{ con };
	unsigned int id = tx.query_value<unsigned int>("SELECT phoneId FROM phone\
													 WHERE phoneNumber = \'" + phoneNumber + "\';");
	tx.exec
	(
		"DELETE FROM phone\
		WHERE phoneId = " + std::to_string(id) + ";"
	);
	tx.commit();
}

void ClientsDB::DeleteClient(const std::string& firstName, const std::string& lastName, const std::string& email)
{
	pqxx::work tx{ con };
	unsigned int id = tx.query_value<unsigned int>("SELECT clientId FROM client\
													 WHERE firstName = \'" + firstName + "\' AND lastName = \'" +\
													lastName + "\' AND email = \'" + email + "\';");

	tx.exec
	(
		"DELETE FROM phone\
		WHERE client_id = " + std::to_string(id) + ";"
	);
	tx.exec
	(
		"DELETE FROM client\
		WHERE clientId = " + std::to_string(id)
	);
	tx.commit();
}

void ClientsDB::DeleteClient(unsigned int id)
{
	pqxx::work tx{ con };
	tx.exec
	(
		"DELETE FROM phone\
		WHERE client_id = " + std::to_string(id) + ";"
	);
	tx.exec
	(
		"DELETE FROM client\
		WHERE clientId = " + std::to_string(id)
	);
	tx.commit();
}


std::vector<Client> ClientsDB::SearchBy(const std::string& param, const std::string& value)
{
	std::vector<Client> clientVec;

	pqxx::work tx{ con };

	std::string searchString = (param == "clientId") ? "SELECT clientId, firstName, lastName, email FROM client\
				WHERE " + param + " = " + value + ";" : "SELECT clientId, firstName, lastName, email FROM client\
				WHERE " + param + " = \'" + value + "\';";

	for (auto [id, fName, lName, email] : tx.query<unsigned int, std::string, std::string, std::string>(searchString))
	{
		clientVec.push_back({ id, std::move(fName), std::move(lName), std::move(email) });
		for (auto [phoneNumber] : tx.query<std::string>("SELECT phoneNumber FROM phone WHERE client_id = " + std::to_string(id)))
			clientVec.back().phoneNumbers.push_back(std::move(phoneNumber));
	}

	return clientVec;
}

std::vector<Client> ClientsDB::SearchByFirstName(const std::string& firstName)
{
	return std::move(SearchBy("firstName", firstName));
}
std::vector<Client> ClientsDB::SearchByLastName(const std::string& lastName)
{
	return std::move(SearchBy("lastName", lastName));
}
std::vector<Client> ClientsDB::SearchByEMail(const std::string& email)
{
	return std::move(SearchBy("email", email));
}

unsigned int ClientsDB::SearchIdByPhone(const std::string& phoneNumber)
{
	pqxx::work tx{ con };
	unsigned int clientId = tx.query_value<unsigned int>("SELECT client_id FROM phone\
													 WHERE phoneNumber = \'" + phoneNumber + "\';");

	return clientId;
}

std::vector<Client> ClientsDB::SearchByPhone(const std::string& phoneNumber)
{
	return std::move(SearchBy("clientId", std::to_string(SearchIdByPhone(phoneNumber))));
}

Client ClientsDB::SearchById(unsigned int id)
{
	return SearchBy("clientId", std::to_string(id)).front();
}

void ClientsDB::PrintClient(Client& cl)
{
	std::cout << "ID: " << cl.id << "\tИмя: " << cl.firstName << "\tФамилия: " << cl.lastName \
		<< "\tEmail: " << cl.email << "\tТелефоны: ";
	for (const auto& phone : cl.phoneNumbers)
		std::cout << phone << "   ";
	std::cout << std::endl;
}
