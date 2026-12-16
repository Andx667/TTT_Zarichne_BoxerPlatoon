//! A line drawn on the map, such as a boundary, a battle handover line or a limit of advance.
//! Place one per line in the world and fill in its points. Every machine draws the lines of its own world, so nothing is replicated.
[EntityEditorProps(category: "TTT/Map", description: "Line drawn on the map, e.g. a boundary or phase line", color: "0 0 255 255")]
class TTT_ZAR_MapLineEntityClass : GenericEntityClass
{
}

class TTT_ZAR_MapLineEntity : GenericEntity
{
	[Attribute(desc: "Points of the line in world coordinates. Only X and Z are used", category: "Map line")]
	protected ref array<vector> m_aPoints;

	[Attribute("", desc: "Text written at both ends of the line, e.g. BHL. Empty for no text", category: "Map line")]
	protected string m_sLabel;

	[Attribute("0 0 0 1", UIWidgets.ColorPicker, category: "Map line")]
	protected ref Color m_Color;

	[Attribute("3", UIWidgets.Slider, desc: "Width in pixels at 1080p", params: "1 10 0.5", category: "Map line")]
	protected float m_fWidth;

	//------------------------------------------------------------------------------------------------
	array<vector> GetPoints()
	{
		return m_aPoints;
	}

	//------------------------------------------------------------------------------------------------
	string GetLabel()
	{
		return m_sLabel;
	}

	//------------------------------------------------------------------------------------------------
	Color GetColor()
	{
		return m_Color;
	}

	//------------------------------------------------------------------------------------------------
	float GetWidth()
	{
		return m_fWidth;
	}

	//------------------------------------------------------------------------------------------------
	override protected void EOnInit(IEntity owner)
	{
		TTT_ZAR_MapLines.Register(this);
	}

	//------------------------------------------------------------------------------------------------
	void TTT_ZAR_MapLineEntity(IEntitySource src, IEntity parent)
	{
		SetEventMask(EntityEvent.INIT);
	}

	//------------------------------------------------------------------------------------------------
	void ~TTT_ZAR_MapLineEntity()
	{
		TTT_ZAR_MapLines.Unregister(this);
	}

#ifdef WORKBENCH
	//------------------------------------------------------------------------------------------------
	//! Shows the line in the World Editor, 2 m above the ground.
	override void _WB_AfterWorldUpdate(float timeSlice)
	{
		if (!m_aPoints || m_aPoints.Count() < 2)
			return;

		BaseWorld world = GetWorld();
		int color = m_Color.PackToInt();
		vector segment[2];
		for (int i = 1, count = m_aPoints.Count(); i < count; i++)
		{
			vector from = m_aPoints[i - 1];
			vector to = m_aPoints[i];
			from[1] = world.GetSurfaceY(from[0], from[2]) + 2;
			to[1] = world.GetSurfaceY(to[0], to[2]) + 2;
			segment[0] = from;
			segment[1] = to;
			Shape.CreateLines(color, ShapeFlags.ONCE | ShapeFlags.NOZBUFFER, segment, 2);
		}
	}
#endif
}

//! Draws all TTT_ZAR_MapLineEntity lines on every map that is opened: the map menu, the map item and the deployment map.
class TTT_ZAR_MapLines
{
	protected static ref array<TTT_ZAR_MapLineEntity> s_aLines;
	protected static ref TTT_ZAR_MapLines s_Instance;

	protected SCR_MapEntity m_MapEntity;
	protected CanvasWidget m_wCanvas;
	protected ref array<ref CanvasWidgetCommand> m_aCommands = {};
	protected ref array<RichTextWidget> m_aLabels = {};

	protected static const int LABEL_SIZE = 18;

	//------------------------------------------------------------------------------------------------
	static void Register(notnull TTT_ZAR_MapLineEntity line)
	{
		if (!s_aLines)
			s_aLines = {};

		if (!s_Instance)
		{
			s_Instance = new TTT_ZAR_MapLines();
			SCR_MapEntity.GetOnMapOpen().Insert(s_Instance.OnMapOpen);
			SCR_MapEntity.GetOnMapClose().Insert(s_Instance.OnMapClose);
		}

		if (!s_aLines.Contains(line))
			s_aLines.Insert(line);
	}

	//------------------------------------------------------------------------------------------------
	static void Unregister(TTT_ZAR_MapLineEntity line)
	{
		if (!s_aLines)
			return;

		s_aLines.RemoveItem(line);
		if (!s_aLines.IsEmpty() || !s_Instance)
			return;

		s_Instance.OnMapClose(null);
		SCR_MapEntity.GetOnMapOpen().Remove(s_Instance.OnMapOpen);
		SCR_MapEntity.GetOnMapClose().Remove(s_Instance.OnMapClose);
		s_Instance = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnMapOpen(MapConfiguration config)
	{
		OnMapClose(config);

		m_MapEntity = SCR_MapEntity.GetMapInstance();
		if (!m_MapEntity || !config || !config.RootWidgetRef)
			return;

		Widget frame = config.RootWidgetRef.FindAnyWidget(SCR_MapConstants.MAP_FRAME_NAME);
		if (!frame)
			frame = config.RootWidgetRef;

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS | WidgetFlags.BLEND;
		m_wCanvas = CanvasWidget.Cast(workspace.CreateWidget(WidgetType.CanvasWidgetTypeID, flags, Color.FromInt(Color.WHITE), 0, frame));
		if (!m_wCanvas)
			return;

		FrameSlot.SetAnchorMin(m_wCanvas, 0, 0);
		FrameSlot.SetAnchorMax(m_wCanvas, 1, 1);
		FrameSlot.SetOffsets(m_wCanvas, 0, 0, 0, 0);
		m_wCanvas.SetDrawCommands(m_aCommands);

		foreach (TTT_ZAR_MapLineEntity line : s_aLines)
		{
			if (!line || line.GetLabel().IsEmpty() || !line.GetPoints())
				continue;

			// one label at each end
			for (int i; i < 2; i++)
			{
				RichTextWidget label = RichTextWidget.Cast(workspace.CreateWidget(WidgetType.RichTextWidgetTypeID, flags, line.GetColor(), 0, frame));
				if (!label)
					continue;

				label.SetText(line.GetLabel());
				label.SetExactFontSize(LABEL_SIZE);
				FrameSlot.SetSizeToContent(label, true);
				FrameSlot.SetAlignment(label, 0.5, 1.1);
				m_aLabels.Insert(label);
			}
		}

		Draw();
		GetGame().GetCallqueue().CallLater(Draw, 0, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnMapClose(MapConfiguration config)
	{
		GetGame().GetCallqueue().Remove(Draw);
		m_aCommands.Clear();

		foreach (RichTextWidget label : m_aLabels)
		{
			if (label)
				label.RemoveFromHierarchy();
		}

		m_aLabels.Clear();
		if (m_wCanvas)
			m_wCanvas.RemoveFromHierarchy();

		m_wCanvas = null;
		m_MapEntity = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Called every frame while a map is open, because the map moves when it is panned or zoomed.
	protected void Draw()
	{
		if (!m_wCanvas || !m_MapEntity || !m_MapEntity.IsOpen())
			return;

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		m_aCommands.Clear();
		int labelIndex;
		int x, y;

		foreach (TTT_ZAR_MapLineEntity line : s_aLines)
		{
			if (!line)
				continue;

			array<vector> points = line.GetPoints();
			if (!points || points.Count() < 2)
				continue;

			LineDrawCommand command = new LineDrawCommand();
			command.m_iColor = line.GetColor().PackToInt();
			command.m_fWidth = workspace.DPIScale(line.GetWidth());
			command.m_fOutlineWidth = 0;
			command.m_Vertices = {};
			foreach (vector point : points)
			{
				m_MapEntity.WorldToScreen(point[0], point[2], x, y, true);
				command.m_Vertices.Insert(x);
				command.m_Vertices.Insert(y);
			}

			m_aCommands.Insert(command);

			if (line.GetLabel().IsEmpty())
				continue;

			// first and last point, in the same order as the labels were created
			for (int i; i < 2; i++)
			{
				if (!m_aLabels.IsIndexValid(labelIndex))
					break;

				vector end = points[0];
				if (i == 1)
					end = points[points.Count() - 1];

				m_MapEntity.WorldToScreen(end[0], end[2], x, y, true);
				FrameSlot.SetPos(m_aLabels[labelIndex], workspace.DPIUnscale(x), workspace.DPIUnscale(y));
				labelIndex++;
			}
		}

		m_wCanvas.SetDrawCommands(m_aCommands);
	}
}
