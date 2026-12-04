/*
 * Copyright (c) 2026 Nordic Semiconductor ASA
 *
 * SPDX-License-Identifier: LicenseRef-Nordic-5-Clause
 */

#include <string.h>
#include <zephyr/ztest.h>
#include <net/icalendar_parser.h>

#define MAX_EVENTS 4

#define CAL_HEADER                \
	"BEGIN:VCALENDAR\r\n"     \
	"VERSION:2.0\r\n"

#define VALID_EVENT                              \
	"BEGIN:VEVENT\r\n"                       \
	"SUMMARY:Second\r\n"                     \
	"LOCATION:Room 2\r\n"                    \
	"DTSTART:20261204T100000Z\r\n"           \
	"DTEND:20261204T110000Z\r\n"             \
	"END:VEVENT\r\n"

static struct icalendar_parser ical;
static struct ical_parser_evt events[MAX_EVENTS];
static size_t event_count;

static int ical_evt_cb(const struct ical_parser_evt *event)
{
	if (event_count < MAX_EVENTS) {
		events[event_count] = *event;
	}
	event_count++;

	return 0;
}

static size_t parse(const char *data)
{
	return ical_parser_parse(&ical, data, strlen(data));
}

static void before(void *fixture)
{
	ARG_UNUSED(fixture);

	memset(events, 0, sizeof(events));
	event_count = 0;
	zassert_ok(ical_parser_init(&ical, ical_evt_cb));
}

ZTEST_SUITE(icalendar_parser, NULL, NULL, before, NULL, NULL);

ZTEST(icalendar_parser, test_valid_event)
{
	const char *data = CAL_HEADER VALID_EVENT;

	zassert_equal(parse(data), strlen(data));
	zassert_equal(event_count, 1);
	zassert_equal(events[0].id, ICAL_EVT_VEVENT);
	zassert_equal(events[0].error, ICAL_ERROR_NONE);
	zassert_str_equal(events[0].ical_com.summary, "Second");
	zassert_str_equal(events[0].ical_com.location, "Room 2");
	zassert_str_equal(events[0].ical_com.dtstart, "20261204T100000Z");
	zassert_str_equal(events[0].ical_com.dtend, "20261204T110000Z");
}

static const struct {
	const char *name;
	enum ical_parser_error_id error;
} malformed_props[] = {
	{ "SUMMARY", ICAL_ERROR_SUMMARY },
	{ "LOCATION", ICAL_ERROR_LOCATION },
	{ "DESCRIPTION", ICAL_ERROR_DESCRIPTION },
	{ "DTSTART", ICAL_ERROR_DTSTART },
	{ "DTEND", ICAL_ERROR_DTEND },
};

/* Property without ":value" as the last component in the stream. */
ZTEST(icalendar_parser, test_malformed_prop_at_end_of_stream)
{
	char data[128];

	ARRAY_FOR_EACH(malformed_props, i) {
		before(NULL);
		snprintk(data, sizeof(data),
			 CAL_HEADER
			 "BEGIN:VEVENT\r\n"
			 "%s\r\n"
			 "END:VEVENT\r\n",
			 malformed_props[i].name);

		zassert_equal(parse(data), strlen(data), "%s", malformed_props[i].name);
		zassert_equal(event_count, 1, "%s", malformed_props[i].name);
		zassert_equal(events[0].id, ICAL_EVT_VEVENT);
		zassert_equal(events[0].error, malformed_props[i].error, "%s",
			      malformed_props[i].name);
	}
}

/* A malformed event must not consume any part of the following component. */
ZTEST(icalendar_parser, test_malformed_prop_followed_by_valid_event)
{
	char data[256];

	ARRAY_FOR_EACH(malformed_props, i) {
		before(NULL);
		snprintk(data, sizeof(data),
			 CAL_HEADER
			 "BEGIN:VEVENT\r\n"
			 "%s\r\n"
			 "SUMMARY:First\r\n"
			 "END:VEVENT\r\n"
			 VALID_EVENT,
			 malformed_props[i].name);

		zassert_equal(parse(data), strlen(data), "%s", malformed_props[i].name);
		zassert_equal(event_count, 2, "%s", malformed_props[i].name);
		zassert_equal(events[0].error, malformed_props[i].error, "%s",
			      malformed_props[i].name);
		zassert_equal(events[1].id, ICAL_EVT_VEVENT);
		zassert_equal(events[1].error, ICAL_ERROR_NONE, "%s",
			      malformed_props[i].name);
		zassert_str_equal(events[1].ical_com.summary, "Second");
	}
}

/* Malformed event whose END:VEVENT arrives in a later chunk. */
ZTEST(icalendar_parser, test_malformed_prop_split_across_calls)
{
	char chunk[128];
	const char *end_chunk = "END:VEVENT\r\n";
	size_t total, parsed;

	ARRAY_FOR_EACH(malformed_props, i) {
		before(NULL);
		snprintk(chunk, sizeof(chunk),
			 CAL_HEADER
			 "BEGIN:VEVENT\r\n"
			 "%s\r\n",
			 malformed_props[i].name);
		total = strlen(chunk) + strlen(end_chunk);

		parsed = parse(chunk);
		zassert_equal(parsed, strlen(CAL_HEADER), "%s", malformed_props[i].name);
		zassert_equal(event_count, 0, "%s", malformed_props[i].name);

		parsed += parse(end_chunk);
		zassert_equal(parsed, total, "%s", malformed_props[i].name);
		zassert_equal(event_count, 1, "%s", malformed_props[i].name);
		zassert_equal(events[0].error, malformed_props[i].error, "%s",
			      malformed_props[i].name);
	}
}

/* END:VCALENDAR is not consumed by the parser. */
ZTEST(icalendar_parser, test_malformed_prop_followed_by_end_of_calendar)
{
	char data[128];
	const char *cal_end = "END:VCALENDAR\r\n";

	ARRAY_FOR_EACH(malformed_props, i) {
		before(NULL);
		snprintk(data, sizeof(data),
			 CAL_HEADER
			 "BEGIN:VEVENT\r\n"
			 "%s\r\n"
			 "END:VEVENT\r\n"
			 "%s",
			 malformed_props[i].name, cal_end);

		zassert_equal(parse(data), strlen(data) - strlen(cal_end), "%s",
			      malformed_props[i].name);
		zassert_equal(event_count, 1, "%s", malformed_props[i].name);
		zassert_equal(events[0].error, malformed_props[i].error, "%s",
			      malformed_props[i].name);
	}
}
