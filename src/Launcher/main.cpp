#pragma once

#include <iostream>
#include "testclass.h"

#include "Base/Threading/Thread.h"

#include "Client/Client.h"

int main()
{
	KE::Thread mainThread("Main");

	KE::Client TestClient; 
	TestClient.Initialise();
	TestClient.Main();

	return 1337;
}