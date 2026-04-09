#include <iostream>
#include <pqxx/pqxx>
#include <string>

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
	void ChangeClientFirstName(const std::string& firstName, const std::string& lastName, const std::string& email, \
									const std::string& newFirstName);
	void ChangeClientLastName(const std::string& firstName, const std::string& lastName, const std::string& email, \
									const std::string& newLastName);
	void ChangeClientEmail(const std::string& firstName, const std::string& lastName, const std::string& email, \
									const std::string& newEmail);
	void DeletePhoneNumber(const std::string& phoneNumber);
	void DeleteClient(const std::string& firstName, const std::string& lastName, const std::string& email);
	void SearhByFirstName(const std::string& firstName);
	void SearhByLastName(const std::string& lastName);
	void SearhByEMail(const std::string& email);
	void SearchByPhone(const std::string& phoneNumber);
private:
	unsigned int SearchIdByPhone(const std::string& phoneNumber);
	void SearchBy(const std::string& param, const std::string& value);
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
		base.AddPhoneNumber( "8-777-955-11-35", "Ivan", "Petrov", "ip@yahoo.com");
		base.AddPhoneNumber( "8-777-955-11-36", "Ivan", "Petrov", "ip@yahoo.com");
		base.AddPhoneNumber( "8-777-955-11-37", "Ivan", "Petrov", "ip@yahoo.com");
		base.DeletePhoneNumber("8-777-955-11-37");
		base.DeleteClient("Vasilii", "Vasiliev", "vas@bk.ru");
		std::cout << "Поиск по имени Ivan" << std::endl;
		base.SearhByFirstName("Ivan");
		std::cout << "Поиск по фамилии Petrov" << std::endl;
		base.SearhByLastName("Petrov");
		std::cout << "Поиск по email" << std::endl;
		base.SearhByEMail("ig@mail.ru");
		std::cout << "Поиск по номеру телефона" << std::endl;
		base.SearchByPhone("8-777-955-11-36");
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

void ClientsDB::SearchBy(const std::string& param, const std::string& value)
{
	pqxx::work tx{ con };
	std::string searchString = (param == "clientId") ? "SELECT clientId, firstName, lastName, email FROM client\
				WHERE " + param + " = " + value + ";" : "SELECT clientId, firstName, lastName, email FROM client\
				WHERE " + param + " = \'" + value + "\';";

	for (auto [id, fName, lName, email] : tx.query<unsigned int, std::string, std::string, std::string>(searchString))
	{
		std::cout << "ID: " << id << "\tИмя: " << fName << "\tФамилия: " << lName << "\tEmail: " << email << "\tТелефоны: ";
		for (auto [phoneNumber] : tx.query<std::string>("SELECT phoneNumber FROM phone WHERE client_id = " + std::to_string(id)))
		{
			std::cout << phoneNumber << "   ";
		}
		std::cout << std::endl;
	}
}

void ClientsDB::SearhByFirstName(const std::string& firstName)
{
	SearchBy("firstName", firstName);
}

void ClientsDB::SearhByLastName(const std::string& lastName)
{
	SearchBy("lastName", lastName);
}

void ClientsDB::SearhByEMail(const std::string& email)
{
	SearchBy("email", email);
}

unsigned int ClientsDB::SearchIdByPhone(const std::string& phoneNumber)
{
	pqxx::work tx{ con };
	unsigned int clientId = tx.query_value<unsigned int>("SELECT client_id FROM phone\
													 WHERE phoneNumber = \'" + phoneNumber + "\';");

	return clientId;
}

void ClientsDB::SearchByPhone(const std::string& phoneNumber)
{
	SearchBy("clientId", std::to_string(SearchIdByPhone(phoneNumber)));
}