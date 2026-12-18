//! Vanilla Defend waypoints re-run their post assignment every 150-180 s (ActivityDefend.bt,
//! "SCR_AI On Waypoint Properties Change" timeout). Each run cancels every soldier's post and hands
//! the posts out again to randomly picked group members, so idle defenders swap posts and walk
//! across the position (and out of trenches) every few minutes.
//! This keeps the vanilla behaviour (turrets first, then smart-action posts, the rest to sector cover)
//! but makes it stable: soldiers are taken in group order and posts in name order, so every run gives
//! each soldier the same post as before. Posts named ..._1, ..._2 are filled first.
modded class SCR_AIAllocateActionsForDefendActivity
{
	override ENodeResult EOnTaskSimulate(AIAgent owner, float dt)
	{
		if (!m_groupOwner)
			return ENodeResult.FAIL;

		if (!m_Mailbox || !m_Utility || !m_RelatedActivity)
			return ENodeResult.FAIL;

		IEntity waypointEnt;
		GetVariableIn(PORT_WAYPOINT, waypointEnt);
		GetVariableIn(PORT_WAYPOINT_RELATED, m_bWaypointRelated);
		GetVariableIn(PORT_PRIORITY_LEVEL, m_fPriorityLevel);

		array<AIAgent> groupMembers = {};
		m_groupOwner.GetAgents(groupMembers);
		if (groupMembers.IsEmpty())
			return ENodeResult.FAIL;

		m_RelatedWaypoint = SCR_DefendWaypoint.Cast(waypointEnt);
		if (!m_RelatedWaypoint)
			return NodeError(this, owner, "Defend Waypoint not provided to the node!");

		SCR_DefendWaypointPreset defendPreset = m_RelatedWaypoint.GetCurrentDefendPreset();
		if (!defendPreset)
			return SCR_AIErrorMessages.NodeErrorDefendPreset(this, owner);

		bool useTurrets = defendPreset.GetUseTurrets();
		bool teleport = m_RelatedWaypoint.GetFastInit();

		array<BaseCompartmentSlot> compartments = {};
		array<AISmartActionComponent> smartActions = {};

		if (useTurrets)
		{
			m_groupOwner.GetAllocatedCompartments(compartments);
			for (int i = compartments.Count() - 1; i >= 0; i--)
			{
				if (!TurretCompartmentSlot.Cast(compartments[i]))
					compartments.Remove(i);
			}
		}

		int numSAToOccupy;
		float fraction = defendPreset.GetFractionOfSA();
		if (fraction > 0)
		{
			m_groupOwner.GetAllocatedSmartActions(smartActions);
			TTT_SortSmartActionsByName(smartActions);
			numSAToOccupy = Math.Round(fraction * smartActions.Count());
		}

		// Group order instead of a random pick, so the same soldier gets the same post every run
		foreach (AIAgent agent : groupMembers)
		{
			if (useTurrets && !compartments.IsEmpty())
			{
				OccupyTurret(agent, compartments[0], teleport);
				compartments.Remove(0);
				continue;
			}

			if (numSAToOccupy > 0 && !smartActions.IsEmpty())
			{
				OccupySA(agent, smartActions[0], teleport);
				smartActions.Remove(0);
				numSAToOccupy--;
				continue;
			}

			m_RelatedActivity.AddAgentToRadialCover(agent);
		}

		if (m_RelatedActivity.GetRadialCoverAgentsCount() > 0)
		{
			m_RelatedActivity.AllocateAgentsToRadialCover();
			m_RelatedActivity.ClearRadialCoverAgents();
		}

		return ENodeResult.SUCCESS;
	}

	//------------------------------------------------------------------------------------------------
	//! Sort by the post entity's name (unnamed posts last, by position) so the order does not depend
	//! on the spatial query
	protected static void TTT_SortSmartActionsByName(notnull array<AISmartActionComponent> smartActions)
	{
		for (int i = 1, count = smartActions.Count(); i < count; i++)
		{
			AISmartActionComponent current = smartActions[i];
			string currentKey = TTT_GetSortKey(current);
			int j = i - 1;
			while (j >= 0 && TTT_GetSortKey(smartActions[j]).Compare(currentKey) > 0)
			{
				smartActions[j + 1] = smartActions[j];
				j--;
			}
			smartActions[j + 1] = current;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static string TTT_GetSortKey(AISmartActionComponent smartAction)
	{
		IEntity postOwner = smartAction.GetOwner();
		if (!postOwner)
			return "~";

		string postName = postOwner.GetName();
		if (!postName.IsEmpty())
			return postName;

		vector pos = postOwner.GetOrigin();
		return "~" + Math.Round(pos[0]).ToString() + "_" + Math.Round(pos[2]).ToString();
	}
}
