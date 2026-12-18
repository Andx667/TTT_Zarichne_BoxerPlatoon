#ifdef WORKBENCH
//! Writes the shapes (roads, forests, lakes...) in the areas of $profile:TTT_Shapes.txt to $profile:TTT_ShapesResult.txt.
//! Input lines: x0 z0 x1 z1. Output: "S <generator classes> <closed> <point count>" followed by one "x z" line per point.
//! Used to draw Gefechtsstreifen and phase lines along roads and tree lines.
[WorkbenchPluginAttribute(name: "TTT: Export shapes", description: "Writes the road and forest shapes in the areas of TTT_Shapes.txt to a text file", wbModules: {"WorldEditor"}, category: "TTT", awesomeFontCode: 0xF5EE)]
class TTT_ZAR_ShapeExportPlugin : WorldEditorPlugin
{
	protected static const string INPUT_FILE = "$profile:TTT_Shapes.txt";
	protected static const string OUTPUT_FILE = "$profile:TTT_ShapesResult.txt";

	// Static, because QueryEntitiesByAABB calls AddShape without this plugin's state
	protected static int s_iCount;

	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		WorldEditorAPI api = ((WorldEditor)Workbench.GetModule(WorldEditor)).GetApi();
		if (!api || !api.GetWorld())
			return;

		FileHandle input = FileIO.OpenFile(INPUT_FILE, FileMode.READ);
		if (!input)
		{
			Print("[TTT] Cannot read " + INPUT_FILE, LogLevel.ERROR);
			return;
		}

		FileHandle output = FileIO.OpenFile(OUTPUT_FILE, FileMode.WRITE);
		if (!output)
		{
			input.Close();
			Print("[TTT] Cannot write " + OUTPUT_FILE, LogLevel.ERROR);
			return;
		}

		output.Close();
		s_iCount = 0;
		string line;
		while (input.ReadLine(line) >= 0)
		{
			array<string> parts = {};
			line.Split(" ", parts, true);
			if (parts.Count() < 4)
				continue;

			AppendLine("# " + line);
			vector min = Vector(parts[0].ToFloat(), -200, parts[1].ToFloat());
			vector max = Vector(parts[2].ToFloat(), 1000, parts[3].ToFloat());
			api.GetWorld().QueryEntitiesByAABB(min, max, AddShape);
		}

		input.Close();
		Print(string.Format("[TTT] %1 shapes written to %2", s_iCount, OUTPUT_FILE), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected static void AppendLine(string text)
	{
		FileHandle output = FileIO.OpenFile(OUTPUT_FILE, FileMode.APPEND);
		if (!output)
			return;

		output.WriteLine(text);
		output.Close();
	}

	//------------------------------------------------------------------------------------------------
	protected static bool AddShape(IEntity entity)
	{
		ShapeEntity shape = ShapeEntity.Cast(entity);
		if (!shape)
			return true;

		// The generators are children of the shape in the editor's entity sources, not in the runtime hierarchy
		string generators;
		WorldEditorAPI api = ((WorldEditor)Workbench.GetModule(WorldEditor)).GetApi();
		IEntitySource src = api.EntityToSource(shape);
		if (src)
		{
			for (int i = 0, count = src.GetNumChildren(); i < count; i++)
			{
				BaseContainer childSrc = src.GetChild(i);
				if (!childSrc)
					continue;

				if (!generators.IsEmpty())
					generators += ",";

				generators += childSrc.GetClassName();
			}
		}

		if (generators.IsEmpty())
			generators = "none";

		array<vector> points = {};
		shape.GetPointsPositions(points);
		FileHandle output = FileIO.OpenFile(OUTPUT_FILE, FileMode.APPEND);
		if (!output)
			return true;

		output.WriteLine(string.Format("S %1 %2 %3", generators, shape.IsClosed(), points.Count()));
		foreach (vector point : points)
		{
			vector world = shape.CoordToParent(point);
			output.WriteLine(string.Format("%1 %2", world[0].ToString(-1, 1), world[2].ToString(-1, 1)));
		}

		output.Close();
		s_iCount++;
		return true;
	}
}
#endif
