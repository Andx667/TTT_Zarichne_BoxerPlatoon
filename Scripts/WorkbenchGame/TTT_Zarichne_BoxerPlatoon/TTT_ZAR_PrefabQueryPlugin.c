#ifdef WORKBENCH
//! Lists the top-level prefab entities in the areas given in $profile:TTT_Query.txt and writes them to
//! $profile:TTT_QueryResult.txt. Input lines: x0 z0 x1 z1 filter1,filter2 (case-insensitive parts of the
//! prefab path; omit to list every prefab). Output lines: prefab x y z yaw sizeX sizeY sizeZ.
//! Used to find trenches, bridges and other features of the open world.
[WorkbenchPluginAttribute(name: "TTT: Query prefabs", description: "Writes the prefabs in the areas of TTT_Query.txt to a text file", wbModules: {"WorldEditor"}, category: "TTT", awesomeFontCode: 0xF002)]
class TTT_ZAR_PrefabQueryPlugin : WorldEditorPlugin
{
	protected static const string INPUT_FILE = "$profile:TTT_Query.txt";
	protected static const string OUTPUT_FILE = "$profile:TTT_QueryResult.txt";

	// Static, because QueryEntitiesByAABB calls AddEntity without this plugin's state
	protected static ref array<string> s_aFilters = {};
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

			s_aFilters.Clear();
			if (parts.Count() > 4)
			{
				parts[4].ToLower();
				parts[4].Split(",", s_aFilters, true);
			}

			vector min = Vector(parts[0].ToFloat(), -200, parts[1].ToFloat());
			vector max = Vector(parts[2].ToFloat(), 1000, parts[3].ToFloat());
			AppendLine("# " + line);
			api.GetWorld().QueryEntitiesByAABB(min, max, AddEntity);
		}

		input.Close();
		Print(string.Format("[TTT] %1 prefabs written to %2", s_iCount, OUTPUT_FILE), LogLevel.NORMAL);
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
	protected static bool AddEntity(IEntity entity)
	{
		if (entity.GetParent() || !entity.GetPrefabData())
			return true;

		string prefab = entity.GetPrefabData().GetPrefabName();
		if (!s_aFilters.IsEmpty())
		{
			string lower = prefab;
			lower.ToLower();
			bool match;
			foreach (string filter : s_aFilters)
			{
				if (lower.Contains(filter))
				{
					match = true;
					break;
				}
			}

			if (!match)
				return true;
		}

		vector min, max;
		entity.GetBounds(min, max);
		vector origin = entity.GetOrigin();
		AppendLine(string.Format("%1 %2 %3 %4 %5 %6 %7 %8", prefab, origin[0].ToString(-1, 1), origin[1].ToString(-1, 1), origin[2].ToString(-1, 1), entity.GetAngles()[1].ToString(-1, 0), (max[0] - min[0]).ToString(-1, 1), (max[1] - min[1]).ToString(-1, 1), (max[2] - min[2]).ToString(-1, 1)));
		s_iCount++;
		return true;
	}
}
#endif
