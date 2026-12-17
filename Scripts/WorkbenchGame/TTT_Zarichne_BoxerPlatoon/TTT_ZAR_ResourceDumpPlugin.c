#ifdef WORKBENCH
//! Lists and dumps game resources for the lines in $profile:TTT_Res.txt and writes them to $profile:TTT_ResResult.txt.
//! Input lines: "list <rootPath> <ext>" (rootPath e.g. $ArmaReforger:Prefabs/Groups)
//! or "dump <path>" (e.g. $ArmaReforger:Prefabs/Groups/INDFOR/Group_FIA_FireTeam.et).
//! Used because the MCP tools cannot read the packed game data.
[WorkbenchPluginAttribute(name: "TTT: Dump resources", description: "Lists and dumps the game resources given in TTT_Res.txt", wbModules: {"WorldEditor"}, category: "TTT", awesomeFontCode: 0xF07C)]
class TTT_ZAR_ResourceDumpPlugin : WorldEditorPlugin
{
	protected static const string INPUT_FILE = "$profile:TTT_Res.txt";
	protected static const string OUTPUT_FILE = "$profile:TTT_ResResult.txt";

	//------------------------------------------------------------------------------------------------
	override void Run()
	{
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

		string line;
		while (input.ReadLine(line) >= 0)
		{
			array<string> parts = {};
			line.Split(" ", parts, true);
			if (parts.Count() < 2)
				continue;

			AppendLine("# " + line);
			if (parts[0] == "list" && parts.Count() >= 3)
				Workbench.SearchResources(AddResource, {parts[2]}, null, parts[1], true);
			else if (parts[0] == "dump")
				DumpFile(parts[1]);
		}

		input.Close();
		Print("[TTT] Resources written to " + OUTPUT_FILE, LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	//! Opens the file for every line, because SearchResources calls AddResource without this plugin's state
	protected static void AppendLine(string text)
	{
		FileHandle output = FileIO.OpenFile(OUTPUT_FILE, FileMode.APPEND);
		if (!output)
			return;

		output.WriteLine(text);
		output.Close();
	}

	//------------------------------------------------------------------------------------------------
	protected static void AddResource(ResourceName resName, string filePath = "")
	{
		AppendLine(resName);
	}

	//------------------------------------------------------------------------------------------------
	protected static void DumpFile(string path)
	{
		FileHandle file = FileIO.OpenFile(path, FileMode.READ);
		if (!file)
		{
			AppendLine("! cannot open " + path);
			return;
		}

		FileHandle output = FileIO.OpenFile(OUTPUT_FILE, FileMode.APPEND);
		string line;
		while (file.ReadLine(line) >= 0)
		{
			output.WriteLine(line);
		}

		output.WriteLine("# end " + path);
		output.Close();
		file.Close();
	}
}
#endif
