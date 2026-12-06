/* IronSide SE event handlers */
. = ALIGN(4);
_ironside_se_event_dispatcher_entry_list_start = .;
KEEP(*(SORT_BY_NAME("._ironside_se_event_dispatcher_entry.*")));
_ironside_se_event_dispatcher_entry_list_end = .;
