/* ██╗  ██╗██████╗  ██████╗ ███████╗
 * ██║ ██╔╝██╔══██╗██╔═══██╗██╔════╝
 * █████╔╝ ██║  ██║██║   ██║███████╗
 * ██╔═██╗ ██║  ██║██║   ██║╚════██║
 * ██║  ██╗██████╔╝╚██████╔╝███████║
 * ╚═╝  ╚═╝╚═════╝  ╚═════╝ ╚══════╝
 * ---------------------------------
 *   find <root> <version> <online>: km_find()'s answer, for volumetest.sh
 * ---------------------------------
 */

#include <stdio.h>
#include <stdlib.h>

#include "medium.h"

int main(int argc, char **argv)
{
	static const char *const word[] = { "none", "boot", "stick" };
	char at[1100] = "";

	if (argc != 4)
		return 2;
	int hit = km_find(argv[1], argv[2], atoi(argv[3]), at, sizeof(at));
	printf("%s %s\n", word[hit], at);
	return 0;
}
