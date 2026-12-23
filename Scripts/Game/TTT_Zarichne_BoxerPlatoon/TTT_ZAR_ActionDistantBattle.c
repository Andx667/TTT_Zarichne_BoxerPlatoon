//! Scenario Framework action: starts a staged firefight at a named entity that carries a CMA_DistantBattleComponent
//! (Congos Mission Architect). Riflemen and machine gun bursts, explosions now and then and tracers, all harmless.
//! Used for the neighbouring units outside the platoon's boundaries, so their fight can be heard as the platoon advances.
//! The battle is sent to every machine by CMA. A late joiner gets the time that is left.
[BaseContainerProps(), SCR_ContainerActionTitle()]
class TTT_ZAR_ActionDistantBattle : SCR_ScenarioFrameworkActionBase
{
	[Attribute(desc: "Name of the entity with the CMA_DistantBattleComponent")]
	protected string m_sBattleEntity;

	[Attribute(defvalue: "150", desc: "Radius of the firefight in metres (5 to 1000)", params: "5 1000 1")]
	protected float m_fRadius;

	[Attribute(defvalue: "240", desc: "How long the firefight lasts, in seconds (10 to 600)", params: "10 600 1")]
	protected float m_fDuration;

	[Attribute(defvalue: "1", uiwidget: UIWidgets.ComboBox, desc: "How heavy the firefight is", enums: { ParamEnum("Light", "0"), ParamEnum("Medium", "1"), ParamEnum("Heavy", "2") })]
	protected int m_iIntensity;

	[Attribute(defvalue: "0", desc: "Seconds to wait before the firefight starts", params: "0 600 1")]
	protected float m_fDelay;

	//------------------------------------------------------------------------------------------------
	override void OnActivate(IEntity object)
	{
		if (!CanActivate())
			return;

		if (m_fDelay > 0)
			GetGame().GetCallqueue().CallLater(StartBattle, m_fDelay * 1000, false);
		else
			StartBattle();
	}

	//------------------------------------------------------------------------------------------------
	protected void StartBattle()
	{
		IEntity entity = GetGame().GetWorld().FindEntityByName(m_sBattleEntity);
		if (!entity)
		{
			Print("TTT_ZAR_ActionDistantBattle: no entity named " + m_sBattleEntity, LogLevel.WARNING);
			return;
		}

		CMA_DistantBattleComponent battle = CMA_DistantBattleComponent.Cast(entity.FindComponent(CMA_DistantBattleComponent));
		if (!battle)
		{
			Print("TTT_ZAR_ActionDistantBattle: " + m_sBattleEntity + " has no CMA_DistantBattleComponent", LogLevel.WARNING);
			return;
		}

		battle.CMA_SetSetting(CMA_ESetting.SIZE_A, m_fRadius);
		battle.CMA_SetSetting(CMA_ESetting.DURATION, m_fDuration);
		battle.CMA_SetSetting(CMA_ESetting.INTENSITY, m_iIntensity);
		battle.CMA_Activate(entity);
	}
}
