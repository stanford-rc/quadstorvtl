/*
 * vtladm: command-line configuration of QUADStor VTL storage, pools,
 * libraries and cartridges, through the same client calls as the web UI.
 *
 * Copyright (C) 2026 The Board of Trustees of the Leland Stanford Junior University
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * Version 2 as published by the Free Software Foundation
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor,
 * Boston, MA  02110-1301, USA.
 */

/*
 * Listings are tab-separated with a header line, so scripts can read them
 * with awk or cut. Exit status: 0 success, 1 the daemon refused or failed
 * (its message goes to stderr), 2 usage error.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>
#include <getopt.h>
#include <tlclntapi.h>
#include <vdevice.h>

#define EXIT_FAIL	1
#define EXIT_USAGE	2
#define REPLY_LEN	4096
#define MAX_SLOTS	200

struct typename {
	int type;
	const char *key;	/* what the command line accepts */
	const char *name;	/* what the web UI shows */
};

static const struct typename library_types[] = {
	{LIBRARY_TYPE_VADIC_SCALAR24, "adic-scalar24", LIBRARY_NAME_VADIC_SCALAR24},
	{LIBRARY_TYPE_VADIC_SCALAR100, "adic-scalar100", LIBRARY_NAME_VADIC_SCALAR100},
	{LIBRARY_TYPE_VADIC_SCALARi2000, "adic-scalar-i2000", LIBRARY_NAME_VADIC_SCALARi2000},
	{LIBRARY_TYPE_VHP_ESL9000, "hp-esl9000", LIBRARY_NAME_VHP_ESL9000},
	{LIBRARY_TYPE_VHP_ESLSERIES, "hp-esl-e", LIBRARY_NAME_VHP_ESLSERIES},
	{LIBRARY_TYPE_VHP_EMLSERIES, "hp-eml-e", LIBRARY_NAME_VHP_EMLSERIES},
	{LIBRARY_TYPE_VIBM_3583, "ibm-3583", LIBRARY_NAME_VIBM_3583},
	{LIBRARY_TYPE_VIBM_3584, "ibm-3584", LIBRARY_NAME_VIBM_3584},
	{LIBRARY_TYPE_VIBM_TS3100, "ibm-ts3100", LIBRARY_NAME_VIBM_TS3100},
	{LIBRARY_TYPE_VHP_MSLSERIES, "hp-msl", LIBRARY_NAME_VHP_MSLSERIES},
	{LIBRARY_TYPE_VHP_MSL6000, "hp-msl6000", LIBRARY_NAME_VHP_MSL6000},
	{LIBRARY_TYPE_VOVL_NEOSERIES, "overland-neo", LIBRARY_NAME_VOVL_NEOSERIES},
	{LIBRARY_TYPE_VQUANTUM_M2500, "quantum-m2500", LIBRARY_NAME_VQUANTUM_M2500},
	{0, NULL, NULL},
};

static const struct typename drive_types[] = {
	{DRIVE_TYPE_VHP_DLTVS80, "hp-dltvs80", DRIVE_NAME_VHP_DLTVS80},
	{DRIVE_TYPE_VHP_DLTVS160, "hp-dltvs160", DRIVE_NAME_VHP_DLTVS160},
	{DRIVE_TYPE_VHP_SDLT220, "hp-sdlt220", DRIVE_NAME_VHP_SDLT220},
	{DRIVE_TYPE_VHP_SDLT320, "hp-sdlt320", DRIVE_NAME_VHP_SDLT320},
	{DRIVE_TYPE_VHP_SDLT600, "hp-sdlt600", DRIVE_NAME_VHP_SDLT600},
	{DRIVE_TYPE_VQUANTUM_SDLT220, "quantum-sdlt220", DRIVE_NAME_VQUANTUM_SDLT220},
	{DRIVE_TYPE_VQUANTUM_SDLT320, "quantum-sdlt320", DRIVE_NAME_VQUANTUM_SDLT320},
	{DRIVE_TYPE_VQUANTUM_SDLT600, "quantum-sdlt600", DRIVE_NAME_VQUANTUM_SDLT600},
	{DRIVE_TYPE_VHP_ULT232, "hp-ult232", DRIVE_NAME_VHP_ULT232},
	{DRIVE_TYPE_VHP_ULT448, "hp-ult448", DRIVE_NAME_VHP_ULT448},
	{DRIVE_TYPE_VHP_ULT460, "hp-ult460", DRIVE_NAME_VHP_ULT460},
	{DRIVE_TYPE_VHP_ULT960, "hp-ult960", DRIVE_NAME_VHP_ULT960},
	{DRIVE_TYPE_VHP_ULT1840, "hp-ult1840", DRIVE_NAME_VHP_ULT1840},
	{DRIVE_TYPE_VHP_ULT3280, "hp-ult3280", DRIVE_NAME_VHP_ULT3280},
	{DRIVE_TYPE_VHP_ULT6250, "hp-ult6250", DRIVE_NAME_VHP_ULT6250},
	{DRIVE_TYPE_VIBM_3580ULT1, "ibm-ult1", DRIVE_NAME_VIBM_3580ULT1},
	{DRIVE_TYPE_VIBM_3580ULT2, "ibm-ult2", DRIVE_NAME_VIBM_3580ULT2},
	{DRIVE_TYPE_VIBM_3580ULT3, "ibm-ult3", DRIVE_NAME_VIBM_3580ULT3},
	{DRIVE_TYPE_VIBM_3580ULT4, "ibm-ult4", DRIVE_NAME_VIBM_3580ULT4},
	{DRIVE_TYPE_VIBM_3580ULT5, "ibm-ult5", DRIVE_NAME_VIBM_3580ULT5},
	{DRIVE_TYPE_VIBM_3580ULT6, "ibm-ult6", DRIVE_NAME_VIBM_3580ULT6},
	{DRIVE_TYPE_VIBM_3580ULT7, "ibm-ult7", DRIVE_NAME_VIBM_3580ULT7},
	{DRIVE_TYPE_VIBM_3580ULT8, "ibm-ult8", DRIVE_NAME_VIBM_3580ULT8},
	{DRIVE_TYPE_VIBM_3580ULT9, "ibm-ult9", DRIVE_NAME_VIBM_3580ULT9},
	{0, NULL, NULL},
};

static const struct typename volume_types[] = {
	{VOL_TYPE_CLEANING, "cleaning", VOL_NAME_CLEANING},
	{VOL_TYPE_DIAGNOSTICS, "diagnostics", VOL_NAME_DIAG},
	{VOL_TYPE_DLT_4, "dlt4", VOL_NAME_DLT_4},
	{VOL_TYPE_VSTAPE, "vstape", VOL_NAME_VSTAPE},
	{VOL_TYPE_SDLT_1, "sdlt1", VOL_NAME_SDLT_1},
	{VOL_TYPE_SDLT_2, "sdlt2", VOL_NAME_SDLT_2},
	{VOL_TYPE_SDLT_3, "sdlt3", VOL_NAME_SDLT_3},
	{VOL_TYPE_LTO_1, "lto1", VOL_NAME_LTO_1},
	{VOL_TYPE_LTO_2, "lto2", VOL_NAME_LTO_2},
	{VOL_TYPE_LTO_3, "lto3", VOL_NAME_LTO_3},
	{VOL_TYPE_LTO_4, "lto4", VOL_NAME_LTO_4},
	{VOL_TYPE_LTO_5, "lto5", VOL_NAME_LTO_5},
	{VOL_TYPE_LTO_6, "lto6", VOL_NAME_LTO_6},
	{VOL_TYPE_LTO_7, "lto7", VOL_NAME_LTO_7},
	{VOL_TYPE_LTO_8, "lto8", VOL_NAME_LTO_8},
	{VOL_TYPE_LTO_9, "lto9", VOL_NAME_LTO_9},
	{0, NULL, NULL},
};

static const char *progname = "vtladm";

static void
usage(void)
{
	fprintf(stderr,
"usage:\n"
"  %1$s types\n"
"  %1$s disk list\n"
"  %1$s disk add DEVICE [--pool POOL]\n"
"  %1$s disk delete DEVICE\n"
"  %1$s disk rescan\n"
"  %1$s pool list\n"
"  %1$s pool add NAME [--worm]\n"
"  %1$s pool delete POOL\n"
"  %1$s library list\n"
"  %1$s library show LIBRARY\n"
"  %1$s library add NAME --type TYPE --slots N --drives COUNT:DRIVETYPE [--drives ...]\n"
"  %1$s library delete LIBRARY\n"
"  %1$s drive list LIBRARY\n"
"  %1$s cartridge list LIBRARY\n"
"  %1$s cartridge add LIBRARY --type VOLTYPE --label LABEL [--count N] [--pool POOL] [--worm]\n"
"  %1$s cartridge delete LIBRARY LABEL\n"
"\n"
"LIBRARY and POOL are a name or a numeric id; TYPE, DRIVETYPE and VOLTYPE are\n"
"a name from '%1$s types' or its number. With --count 1 (the default) LABEL is\n"
"the whole barcode, e.g. P00005L5; with a larger count it is the numeric\n"
"prefix, e.g. P00000, and the daemon appends the type suffix (L5).\n",
	    progname);
	exit(EXIT_USAGE);
}

static void
fail(const char *what, const char *reply)
{
	if (reply && reply[0])
		fprintf(stderr, "%s: %s: %s\n", progname, what, reply);
	else
		fprintf(stderr, "%s: %s failed\n", progname, what);
	exit(EXIT_FAIL);
}

static int
parse_int(const char *s, int *val)
{
	char *end;
	long v;

	if (!s || !*s)
		return -1;
	v = strtol(s, &end, 10);
	if (*end || v < 0 || v > 0x7FFFFFFF)
		return -1;
	*val = (int)v;
	return 0;
}

static int
lookup_type(const struct typename *table, const char *s)
{
	int i, v;

	for (i = 0; table[i].key; i++) {
		if (strcasecmp(table[i].key, s) == 0)
			return table[i].type;
	}
	if (parse_int(s, &v) == 0) {
		for (i = 0; table[i].key; i++) {
			if (table[i].type == v)
				return v;
		}
	}
	return -1;
}

static const char *
type_key(const struct typename *table, int type)
{
	int i;

	for (i = 0; table[i].key; i++) {
		if (table[i].type == type)
			return table[i].key;
	}
	return "unknown";
}

static void
print_types(const char *kind, const struct typename *table)
{
	int i;

	for (i = 0; table[i].key; i++)
		printf("%s\t%d\t%s\t%s\n", kind, table[i].type, table[i].key, table[i].name);
}

static void
make_tempfile(char *path)
{
	int fd;

	strcpy(path, MSKTEMP_PREFIX);
	fd = mkstemp(path);
	if (fd == -1) {
		fprintf(stderr, "%s: cannot create a temporary file under /quadstorvtl/tmp\n", progname);
		exit(EXIT_FAIL);
	}
	close(fd);
}

/* Pools */

static void
load_pools(struct group_list *pools)
{
	if (tl_client_list_groups(pools, MSG_ID_LIST_GROUP) != 0)
		fail("listing pools", NULL);
}

static struct group_info *
find_pool(struct group_list *pools, const char *s)
{
	struct group_info *g;
	int id;
	int byid = (parse_int(s, &id) == 0);

	TAILQ_FOREACH(g, pools, q_entry) {
		if (strcmp(g->name, s) == 0 || (byid && g->group_id == (uint32_t)id))
			return g;
	}
	return NULL;
}

static uint32_t
pool_id(const char *s)
{
	struct group_list pools;
	struct group_info *g;
	uint32_t id;

	load_pools(&pools);
	g = find_pool(&pools, s);
	if (!g) {
		fprintf(stderr, "%s: no pool '%s'\n", progname, s);
		exit(EXIT_FAIL);
	}
	id = g->group_id;
	group_list_free(&pools);
	return id;
}

static int
cmd_pool(int argc, char **argv)
{
	char reply[REPLY_LEN];
	struct group_list pools;
	struct group_info *g;

	reply[0] = 0;
	if (argc == 1 && strcmp(argv[0], "list") == 0) {
		load_pools(&pools);
		printf("id\tname\tdisks\tworm\n");
		TAILQ_FOREACH(g, &pools, q_entry)
			printf("%u\t%s\t%d\t%s\n", g->group_id, g->name, g->disks, g->worm ? "yes" : "no");
		group_list_free(&pools);
		return 0;
	}
	if (argc >= 2 && strcmp(argv[0], "add") == 0) {
		int worm = 0;

		if (argc == 3 && strcmp(argv[2], "--worm") == 0)
			worm = 1;
		else if (argc != 2)
			usage();
		if (strlen(argv[1]) >= TL_MAX_NAME_LEN)
			fail("pool add", "name too long");
		if (tl_client_add_group(argv[1], worm, reply) != 0)
			fail("pool add", reply);
		printf("added pool %s\n", argv[1]);
		return 0;
	}
	if (argc == 2 && strcmp(argv[0], "delete") == 0) {
		if (tl_client_delete_group(pool_id(argv[1]), reply) != 0)
			fail("pool delete", reply);
		printf("deleted pool %s\n", argv[1]);
		return 0;
	}
	usage();
	return EXIT_USAGE;
}

/* Disks */

static int
cmd_disk(int argc, char **argv)
{
	char reply[REPLY_LEN];

	reply[0] = 0;
	if (argc == 1 && strcmp(argv[0], "list") == 0) {
		struct d_list all, configured;
		struct physdisk *disk, *conf;

		TAILQ_INIT(&all);
		TAILQ_INIT(&configured);
		if (tl_client_list_disks(&configured, MSG_ID_GET_CONFIGURED_DISKS) != 0)
			fail("listing configured disks", NULL);
		if (tl_client_list_disks(&all, MSG_ID_LIST_DISKS) != 0)
			fail("listing disks", NULL);
		printf("id\tdevice\tvendor\tmodel\tserial\tpool\tsize_bytes\tused_bytes\tstate\n");
		TAILQ_FOREACH(disk, &all, q_entry) {
			conf = disk_configured(disk, &configured);
			if (conf)
				printf("%u", conf->bid);
			else
				printf("-");
			printf("\t%s\t%.8s\t%.16s\t%.*s\t%s\t%llu\t",
			    disk->info.multipath ? disk->info.mdevname : disk->info.devname,
			    disk->info.vendor, disk->info.product,
			    disk->info.serial_len, disk->info.serialnumber,
			    conf ? conf->group_name : "-",
			    (unsigned long long)disk->size);
			if (conf)
				printf("%llu\tconfigured\n", (unsigned long long)conf->used);
			else
				printf("-\tavailable\n");
		}
		TAILQ_FOREACH(disk, &configured, q_entry) {
			if (disk->info.online)
				continue;
			printf("%u\t-\t%.8s\t%.16s\t%.*s\t%s\t-\t-\toffline\n", disk->bid,
			    disk->info.vendor, disk->info.product,
			    disk->info.serial_len, disk->info.serialnumber, disk->group_name);
		}
		return 0;
	}
	if (argc == 1 && strcmp(argv[0], "rescan") == 0) {
		if (tl_client_rescan_disks() != 0)
			fail("disk rescan", NULL);
		printf("rescanned disks\n");
		return 0;
	}
	if (argc >= 2 && strcmp(argv[0], "add") == 0) {
		uint32_t group_id = 0;

		if (argc == 4 && strcmp(argv[2], "--pool") == 0)
			group_id = pool_id(argv[3]);
		else if (argc != 2)
			usage();
		if (tl_client_add_disk(argv[1], group_id, reply) != 0)
			fail("disk add", reply);
		printf("added disk %s\n", argv[1]);
		return 0;
	}
	if (argc == 2 && strcmp(argv[0], "delete") == 0) {
		if (tl_client_delete_disk(argv[1], reply) != 0)
			fail("disk delete", reply);
		printf("deleted disk %s\n", argv[1]);
		return 0;
	}
	usage();
	return EXIT_USAGE;
}

/* Libraries */

/* The tl_id of the library named or numbered by s, or -1. */
static int
find_library(const char *s)
{
	char tempfile[100];
	char buf[256];
	FILE *fp;
	int id, found = -1;
	int byid = (parse_int(s, &id) == 0);

	make_tempfile(tempfile);
	if (tl_client_list_vtls(tempfile) != 0) {
		remove(tempfile);
		fail("listing libraries", NULL);
	}
	fp = fopen(tempfile, "r");
	if (!fp) {
		remove(tempfile);
		fail("reading the library list", NULL);
	}
	while (found < 0 && fgets(buf, sizeof(buf), fp)) {
		struct vdevice *vdevice;

		if (strcmp(buf, "<vdevice>\n"))
			break;
		vdevice = parse_vdevice(fp);
		if (!vdevice)
			continue;
		if (vdevice->type == T_CHANGER &&
		    (strcmp(vdevice->name, s) == 0 || (byid && vdevice->tl_id == id)))
			found = vdevice->tl_id;
		free_vdevice(vdevice);
	}
	fclose(fp);
	remove(tempfile);
	return found;
}

static int
library_id(const char *s)
{
	int tl_id = find_library(s);

	if (tl_id < 0) {
		fprintf(stderr, "%s: no library '%s'\n", progname, s);
		exit(EXIT_FAIL);
	}
	return tl_id;
}

/*
 * The full configuration of a library, with its drives and cartridges.
 * MSG_ID_VTL_DRIVE_INFO also asks the kernel which cartridge each drive
 * holds; MSG_ID_VTL_INFO reports every drive as holding "none".
 */
static struct vtlconf *
library_info(int tl_id, int msg_id)
{
	char tempfile[100];
	char buf[256];
	FILE *fp;
	struct vdevice *vdevice = NULL;

	make_tempfile(tempfile);
	if (tl_client_vtl_info(tempfile, tl_id, msg_id) != 0) {
		remove(tempfile);
		fail("reading the library configuration", NULL);
	}
	fp = fopen(tempfile, "r");
	if (fp) {
		if (fgets(buf, sizeof(buf), fp))
			vdevice = parse_vdevice(fp);
		fclose(fp);
	}
	remove(tempfile);
	if (!vdevice || vdevice->type != T_CHANGER)
		fail("reading the library configuration", NULL);
	return (struct vtlconf *)vdevice;
}

static int
library_add(int argc, char **argv)
{
	const char *name;
	int type = -1, slots = 0, ndrives = 0, i, c, tl_id;
	int counts[TL_MAX_DRIVES], dtypes[TL_MAX_DRIVES], ngroups = 0;
	char tempfile[100];
	char reply[REPLY_LEN];
	FILE *fp;
	static struct option opts[] = {
		{"type", required_argument, NULL, 't'},
		{"slots", required_argument, NULL, 's'},
		{"drives", required_argument, NULL, 'd'},
		{NULL, 0, NULL, 0},
	};

	if (argc < 2 || argv[1][0] == '-')
		usage();
	name = argv[1];
	optind = 2;
	while ((c = getopt_long(argc, argv, "", opts, NULL)) != -1) {
		char *colon;

		switch (c) {
		case 't':
			type = lookup_type(library_types, optarg);
			if (type < 0)
				fail("library add", "unknown library type; see 'vtladm types'");
			break;
		case 's':
			if (parse_int(optarg, &slots) != 0 || slots < 1 || slots > MAX_SLOTS)
				fail("library add", "--slots must be between 1 and 200");
			break;
		case 'd':
			colon = strchr(optarg, ':');
			if (!colon)
				fail("library add", "--drives takes COUNT:DRIVETYPE");
			*colon = 0;
			if (ngroups == TL_MAX_DRIVES || parse_int(optarg, &counts[ngroups]) != 0 || counts[ngroups] < 1)
				fail("library add", "bad --drives count");
			dtypes[ngroups] = lookup_type(drive_types, colon + 1);
			if (dtypes[ngroups] < 0)
				fail("library add", "unknown drive type; see 'vtladm types'");
			ndrives += counts[ngroups];
			ngroups++;
			break;
		default:
			usage();
		}
	}
	if (optind != argc || type < 0 || !slots || !ngroups)
		usage();
	if (strlen(name) >= TL_MAX_NAME_LEN)
		fail("library add", "name too long");
	if (ndrives > TL_MAX_DRIVES) {
		fprintf(stderr, "%s: library add: %d drives requested, a library holds at most %d\n",
		    progname, ndrives, TL_MAX_DRIVES);
		exit(EXIT_FAIL);
	}
	if (find_library(name) >= 0)
		fail("library add", "a library with that name exists");

	/* the same configuration file the web UI's addvtlpost writes */
	make_tempfile(tempfile);
	fp = fopen(tempfile, "w");
	if (!fp) {
		remove(tempfile);
		fail("writing the library configuration", NULL);
	}
	fprintf(fp, "<vtlconf>\n");
	fprintf(fp, "name: %s\n", name);
	fprintf(fp, "slots: %d\n", slots);
	fprintf(fp, "type: %d\n", type);
	ndrives = 0;
	for (i = 0; i < ngroups; i++) {
		int j;

		for (j = 0; j < counts[i]; j++, ndrives++) {
			fprintf(fp, "<drive>\n");
			fprintf(fp, "name: drive%d\n", ndrives);
			fprintf(fp, "type: %d\n", dtypes[i]);
			fprintf(fp, "</drive>\n");
		}
	}
	fclose(fp);

	reply[0] = 0;
	tl_id = -1;
	if (tl_client_add_vtl_conf(tempfile, &tl_id, reply) != 0 || tl_id < 0) {
		remove(tempfile);
		fail("library add", reply);
	}
	remove(tempfile);
	printf("added library %s id %d\n", name, tl_id);
	return 0;
}

static int
cmd_library(int argc, char **argv)
{
	if (argc == 1 && strcmp(argv[0], "list") == 0) {
		char tempfile[100];
		char buf[256];
		FILE *fp;

		make_tempfile(tempfile);
		if (tl_client_list_vtls(tempfile) != 0) {
			remove(tempfile);
			fail("listing libraries", NULL);
		}
		fp = fopen(tempfile, "r");
		if (!fp) {
			remove(tempfile);
			fail("reading the library list", NULL);
		}
		printf("id\tname\ttype\n");
		while (fgets(buf, sizeof(buf), fp)) {
			struct vdevice *vdevice;

			if (strcmp(buf, "<vdevice>\n"))
				break;
			vdevice = parse_vdevice(fp);
			if (!vdevice)
				continue;
			if (vdevice->type == T_CHANGER)
				printf("%d\t%s\t%s\n", vdevice->tl_id, vdevice->name,
				    type_key(library_types, ((struct vtlconf *)vdevice)->type));
			free_vdevice(vdevice);
		}
		fclose(fp);
		remove(tempfile);
		return 0;
	}
	if (argc == 2 && strcmp(argv[0], "show") == 0) {
		struct vtlconf *vtlconf = library_info(library_id(argv[1]), MSG_ID_VTL_INFO);
		struct vdevice *vdevice = &vtlconf->vdevice;
		struct tdriveconf *dconf;
		struct vcartridge *vc;
		int ndrives = 0, ncarts = 0;

		TAILQ_FOREACH(dconf, &vtlconf->drive_list, q_entry)
			ndrives++;
		TAILQ_FOREACH(vc, &vdevice->vol_list, q_entry)
			ncarts++;
		printf("id\t%d\n", vdevice->tl_id);
		printf("name\t%s\n", vdevice->name);
		printf("type\t%s\n", type_key(library_types, vtlconf->type));
		printf("serial\t%s\n", vdevice->serialnumber);
		printf("slots\t%d\n", vtlconf->slots);
		printf("ieports\t%d\n", vtlconf->ieports);
		printf("drives\t%d\n", ndrives);
		printf("cartridges\t%d\n", ncarts);
		free_vdevice(vdevice);
		return 0;
	}
	if (argc >= 1 && strcmp(argv[0], "add") == 0)
		return library_add(argc, argv);
	if (argc == 2 && strcmp(argv[0], "delete") == 0) {
		int tl_id = library_id(argv[1]);

		if (tl_client_delete_vtl_conf(tl_id) != 0)
			fail("library delete", NULL);
		printf("deleted library %s\n", argv[1]);
		return 0;
	}
	usage();
	return EXIT_USAGE;
}

static int
cmd_drive(int argc, char **argv)
{
	struct vtlconf *vtlconf;
	struct tdriveconf *dconf;

	if (!(argc == 2 && strcmp(argv[0], "list") == 0))
		usage();
	vtlconf = library_info(library_id(argv[1]), MSG_ID_VTL_DRIVE_INFO);
	printf("target\tname\ttype\tserial\tloaded\n");
	TAILQ_FOREACH(dconf, &vtlconf->drive_list, q_entry) {
		printf("%d\t%s\t%s\t%s\t%s\n", dconf->vdevice.target_id, dconf->vdevice.name,
		    type_key(drive_types, dconf->type), dconf->vdevice.serialnumber,
		    (dconf->tape_label[0] && strcmp(dconf->tape_label, "none")) ? dconf->tape_label : "-");
	}
	free_vdevice(&vtlconf->vdevice);
	return 0;
}

/* Cartridges */

static int
cartridge_add(int argc, char **argv)
{
	static struct option opts[] = {
		{"type", required_argument, NULL, 't'},
		{"label", required_argument, NULL, 'l'},
		{"count", required_argument, NULL, 'c'},
		{"pool", required_argument, NULL, 'p'},
		{"worm", no_argument, NULL, 'w'},
		{NULL, 0, NULL, 0},
	};
	const char *label = NULL, *pool = NULL;
	int voltype = -1, count = 1, worm = 0, c, tl_id;
	uint32_t group_id = 0;
	char labelbuf[40];
	char reply[REPLY_LEN];

	if (argc < 2 || argv[1][0] == '-')
		usage();
	optind = 2;
	while ((c = getopt_long(argc, argv, "", opts, NULL)) != -1) {
		switch (c) {
		case 't':
			voltype = lookup_type(volume_types, optarg);
			if (voltype < 0)
				fail("cartridge add", "unknown volume type; see 'vtladm types'");
			break;
		case 'l':
			label = optarg;
			break;
		case 'c':
			if (parse_int(optarg, &count) != 0 || count < 1)
				fail("cartridge add", "--count must be 1 or more");
			break;
		case 'p':
			pool = optarg;
			break;
		case 'w':
			worm = 1;
			break;
		default:
			usage();
		}
	}
	if (optind != argc || voltype < 0 || !label)
		usage();
	if (strlen(label) >= sizeof(labelbuf))
		fail("cartridge add", "label too long");
	strcpy(labelbuf, label);
	tl_id = library_id(argv[1]);
	if (pool)
		group_id = pool_id(pool);

	reply[0] = 0;
	if (tl_client_add_vol_conf(group_id, labelbuf, tl_id, voltype, count, worm, reply) != 0)
		fail("cartridge add", reply);
	printf("added %d cartridge(s) to %s\n", count, argv[1]);
	return 0;
}

static int
cmd_cartridge(int argc, char **argv)
{
	struct vtlconf *vtlconf;
	struct vcartridge *vc;

	if (argc == 2 && strcmp(argv[0], "list") == 0) {
		vtlconf = library_info(library_id(argv[1]), MSG_ID_VTL_INFO);
		printf("label\tpool\telement\taddress\ttype\tworm\tsize_bytes\tused_pct\tstatus\n");
		TAILQ_FOREACH(vc, &vtlconf->vdevice.vol_list, q_entry) {
			const char *status = "active";

			if (vc->loaderror)
				status = "load-error";
			else if (vc->vstatus & MEDIA_STATUS_EXPORTED)
				status = "exported";
			printf("%s\t%s\t%s\t%u\t%s\t%s\t%llu\t%d\t%s\n", vc->label, vc->group_name,
			    get_element_type_str(vc->elem_type), vc->elem_address,
			    type_key(volume_types, vc->type), vc->worm ? "yes" : "no",
			    (unsigned long long)vc->size, usage_percentage(vc->size, vc->used), status);
		}
		free_vdevice(&vtlconf->vdevice);
		return 0;
	}
	if (argc >= 1 && strcmp(argv[0], "add") == 0)
		return cartridge_add(argc, argv);
	if (argc == 3 && strcmp(argv[0], "delete") == 0) {
		int tl_id = library_id(argv[1]);
		uint32_t tape_id = 0;
		int found = 0;

		vtlconf = library_info(tl_id, MSG_ID_VTL_INFO);
		TAILQ_FOREACH(vc, &vtlconf->vdevice.vol_list, q_entry) {
			if (strcmp(vc->label, argv[2]) == 0) {
				tape_id = vc->tape_id;
				found = 1;
				break;
			}
		}
		free_vdevice(&vtlconf->vdevice);
		if (!found) {
			fprintf(stderr, "%s: no cartridge '%s' in library '%s'\n", progname, argv[2], argv[1]);
			exit(EXIT_FAIL);
		}
		if (tl_client_delete_vol_conf(tl_id, tape_id) != 0)
			fail("cartridge delete", NULL);
		printf("deleted cartridge %s\n", argv[2]);
		return 0;
	}
	usage();
	return EXIT_USAGE;
}

int
main(int argc, char **argv)
{
	if (argc < 2)
		usage();
	if (strcmp(argv[1], "types") == 0 && argc == 2) {
		printf("kind\tnumber\tkey\tname\n");
		print_types("library", library_types);
		print_types("drive", drive_types);
		print_types("volume", volume_types);
		return 0;
	}
	if (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "help") == 0)
		usage();
	if (geteuid() != 0) {
		fprintf(stderr, "%s: must be run as root\n", progname);
		return EXIT_FAIL;
	}
	if (strcmp(argv[1], "disk") == 0)
		return cmd_disk(argc - 2, argv + 2);
	if (strcmp(argv[1], "pool") == 0)
		return cmd_pool(argc - 2, argv + 2);
	if (strcmp(argv[1], "library") == 0)
		return cmd_library(argc - 2, argv + 2);
	if (strcmp(argv[1], "drive") == 0)
		return cmd_drive(argc - 2, argv + 2);
	if (strcmp(argv[1], "cartridge") == 0)
		return cmd_cartridge(argc - 2, argv + 2);
	usage();
	return EXIT_USAGE;
}
