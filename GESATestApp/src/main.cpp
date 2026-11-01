#include "GESA.h"
#include "tests/SceneTests.h"

int main()
{
	GESA::init();

	Tests::testCreateAndPopulate();

	while (GESA::run())
	{

	}
	
	GESA::shutdown();
	return 0;
}