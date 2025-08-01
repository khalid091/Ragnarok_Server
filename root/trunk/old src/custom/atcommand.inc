// Copyright (c) rAthena Dev Teams - Licensed under GNU GPL
// For more information, see LICENCE in the main folder

/**
 * Custom Atcommands
 * Place the body of custom atcommands in this file.
 * Format:
 *	ACMD_FUNC(command_name)
 *	{
 *		<code>;
 *	}
 **/

//ACMD_FUNC(newcommand)
//{
//	clif_displaymessage(fd, "It works!");
//	clif_specialeffect(&sd->bl, EF_HEARTCASTING, AREA);
//	return 0;
//}

ACMD_FUNC(killnotify)
{
	nullpo_retr(-1, sd);
	if (!message || !*message) {
		clif_displaymessage(fd, "Please enter a valid option (usage: @killnotify <options>)");
		clif_displaymessage(fd, "Options:");
		clif_displaymessage(fd, "   B - BG");
		clif_displaymessage(fd, "   G - GVG");
		clif_displaymessage(fd, "   P - PVP");
		clif_displaymessage(fd, "Samples:");
		clif_displaymessage(fd, "   @killnotify BGP : To display killnotify on BG, GVG, and PVP.");
		clif_displaymessage(fd, "   @killnotify P   : To display killnotify on PVP only.");
		clif_displaymessage(fd, "   @killnotify off : To turn off killnotify.");
	} else if (!strcmpi(message, "off")) {
		sd->state.killnotify = 0;
		clif_displaymessage(fd, "Kill / Death Notification OFF");
	} else {
		if (strstr(message, "B"))
			sd->state.killnotify |= 1;
		if (strstr(message, "G"))
			sd->state.killnotify |= 2;
		if (strstr(message, "P"))
			sd->state.killnotify |= 4;

		clif_displaymessage(fd, "Kill / Death Notification:");
		sprintf(atcmd_output, "BG: %s | GVG: %s | PVP: %s",
			(sd->state.killnotify & 1) ? "ON" : "OFF",
			(sd->state.killnotify & 2) ? "ON" : "OFF",
			(sd->state.killnotify & 4) ? "ON" : "OFF");
		clif_displaymessage(fd, atcmd_output);
	}
	return 0;
}

ACMD_FUNC(god)
{
	nullpo_retr(-1, sd);

	if (!sd->state.god_mode) {
		sd->state.god_mode = 1;
		clif_displaymessage(fd, "God Mode: Active");
	} else {
		sd->state.god_mode = 0;
		clif_displaymessage(fd, "God Mode: Inactive");
	}
	return 0;
}

ACMD_FUNC(juggernaut)
{
	nullpo_retr(-1, sd);

	if (!sd->state.juggernaut) {
		sd->state.juggernaut = 1;
		clif_displaymessage(fd, "Juggernaut Mode: Active");
	} else {
		sd->state.juggernaut = 0;
		clif_displaymessage(fd, "Juggernaut Mode: Inactive");
	}
	return 0;
}

ACMD_FUNC(ecall)
{
	int skillnum = 10013, skilllv = 0;
	t_tick tick = gettick();

	if( !sd->status.guild_id )
		return -1;

	if( sd->state.gmaster_flag )
		skilllv = guild_checkskill(sd->guild, skillnum);
	else {
		clif_displaymessage(fd, "This command is reserved for Guild Leaders Only.");
		return -1;
	}

	if( pc_cant_act(sd) || pc_issit(sd) || skill_isNotOk(skillnum, sd) || sd->ud.skilltimer != -1 || sd->sc.option&(OPTION_WEDDING|OPTION_XMAS|OPTION_SUMMER) || sd->sc.data[SC_BASILICA] )
		return -1;

	if( DIFF_TICK(tick, sd->ud.canact_tick) < 0 )
		return -1;

	if( sd->menuskill_id )
	{
		if( sd->menuskill_id == SA_TAMINGMONSTER )
			sd->menuskill_id = sd->menuskill_val = 0; //Cancel pet capture.
		else if( sd->menuskill_id != SA_AUTOSPELL )
			return -1; //Can't use skills while a menu is open.
	}

	sd->skillitem = sd->skillitemlv = 0;
	if( skilllv ) unit_skilluse_id(&sd->bl, sd->bl.id, skillnum, skilllv);
	return 0;
}

ACMD_FUNC(guildskillcooldown)
{
	nullpo_retr(-1, sd);
	int i, skill_id;
	int64 min, sec;
	t_tick tick;
	char output[CHAT_SIZE_MAX], minute[CHAT_SIZE_MAX], second[CHAT_SIZE_MAX];

	for(skill_id = GD_BATTLEORDER; skill_id <= GD_EMERGENCYCALL; skill_id++) {
		i = skill_blockpc_get(sd, skill_id);
		if(sd->scd[i] && sd->scd[i]->timer) {
			const struct TimerData* timer = get_timer(sd->scd[i]->timer);
			tick = DIFF_TICK(timer->tick, gettick()) / 1000;

			if(tick) {
				min = tick / 60;
				sec = tick - min * 60;

				if(min > 1)
					sprintf(minute, "%lld minutes", min);
				else
					sprintf(minute, "%lld minute", min);
				if(sec > 1)
					sprintf(second, "%lld seconds", sec);
				else
					sprintf(second, "%lld second", sec);

				if(min && sec)
					sprintf(output, "[%s] ready in %s %s", skill_get_desc(skill_id), minute, second);
				else if(min && !sec)
					sprintf(output, "[%s] ready in %s", skill_get_desc(skill_id), minute);
				else if(!min && sec)
					sprintf(output, "[%s] ready in %s", skill_get_desc(skill_id), second);
				else
					sprintf(output, "[%s] is almost ready", skill_get_desc(skill_id));

				clif_messagecolor(&sd->bl, color_table[COLOR_RED], output, false, SELF);
			}
			memset(minute, 0, strlen(minute));
			memset(second, 0, strlen(second));
		} else {
			sprintf(output, "[%s] is ready", skill_get_desc(skill_id));
			clif_messagecolor(&sd->bl, color_table[COLOR_CYAN], output, false, SELF);
		}
		memset(output, 0, strlen(output));
	}
	return 0;
}

ACMD_FUNC(who4) {
	struct map_session_data *pl_sd = NULL;
	struct s_mapiterator *iter = NULL;	
	char player_name[NAME_LENGTH] = "";
	int count = 0;
	int level = 0;
	StringBuf buf;

	nullpo_retr(-1, sd);

	sscanf(message, "%23s", player_name);

	level = pc_get_group_level(sd);
	StringBuf_Init(&buf);

	iter = mapit_getallusers();
	for (pl_sd = (TBL_PC*)mapit_first(iter); mapit_exists(iter); pl_sd = (TBL_PC*)mapit_next(iter))	{
		if (!((pc_has_permission(pl_sd, PC_PERM_HIDE_SESSION) || pc_isinvisible(pl_sd)) && pc_get_group_level(pl_sd) > level)) { // you can look only lower or same level
			if (stristr(pl_sd->status.name, player_name) == NULL) // search with no case sensitive
				continue;

			if (!pl_sd->state.autotrade) { // do not show characters on autotrade mode but count them as online player
				struct party_data *p = party_search(pl_sd->status.party_id);
				struct guild *g = pl_sd->guild;

				StringBuf_Printf(&buf, msg_txt(sd,343), pl_sd->status.name); // "Name: %s "
				if (pc_get_group_id(pl_sd) > 0) // Player title, if exists
					StringBuf_Printf(&buf, msg_txt(sd,344), pc_group_id2name(pc_get_group_id(pl_sd))); // "(%s) "
				if (p != NULL)
					StringBuf_Printf(&buf, msg_txt(sd,345), p->party.name); // " | Party: '%s'"
				if (g != NULL)
					StringBuf_Printf(&buf, msg_txt(sd,346), g->name); // " | Guild: '%s'"
				clif_displaymessage(fd, StringBuf_Value(&buf));
				StringBuf_Clear(&buf);
				count++;
			}
		}
	}
	mapit_free(iter);

	if (count == 0)
		StringBuf_Printf(&buf, msg_txt(sd,28)); // No player found.
	else if (count == 1)
		StringBuf_Printf(&buf, msg_txt(sd,29)); // 1 player found.
	else
		StringBuf_Printf(&buf, msg_txt(sd,30), count); // %d players found.

	clif_displaymessage(fd, StringBuf_Value(&buf));
	StringBuf_Destroy(&buf);
	return 0;
}
