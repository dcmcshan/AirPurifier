# PlantUML Setup Guide

## Downloaded Files

✅ **plantuml-official.jar** (24.0MB) - Latest official PlantUML release
✅ **plantuml.jar** (20.9MB) - Previous version

**Location**: `/Users/danielmcshan/GitHub/AirPurifier/plantuml-official.jar`

## Setup Options

### Option 1: Use Local PlantUML.jar (Recommended)

#### For VSCode with Markdown Preview Enhanced Extension:

1. Install the "Markdown Preview Enhanced" extension in VSCode
2. Open VSCode Settings (Cmd+,)
3. Search for "markdown-preview-enhanced.plantumlJarPath"
4. Set the value to: `/Users/danielmcshan/GitHub/AirPurifier/plantuml-official.jar`

#### For coc.nvim:

Add to your `coc-settings.json`:
```json
{
  "markdown-preview-enhanced.plantumlJarPath": "/Users/danielmcshan/GitHub/AirPurifier/plantuml-official.jar"
}
```

### Option 2: Use Online PlantUML Server

#### For VSCode with Markdown Preview Enhanced Extension:

1. Open VSCode Settings (Cmd+,)
2. Search for "markdown-preview-enhanced.plantumlServer"
3. Set the value to: `https://kroki.io/plantuml/svg/`

#### For coc.nvim:

Add to your `coc-settings.json`:
```json
{
  "markdown-preview-enhanced.plantumlServer": "https://kroki.io/plantuml/svg/"
}
```

## Testing the Setup

### Command Line Test:
```bash
cd /Users/danielmcshan/GitHub/AirPurifier
java -jar plantuml-official.jar -version
```

### Generate Diagrams from UI.md:
```bash
java -jar plantuml-official.jar UI.md
```

This will create PNG images for all PlantUML diagrams in the UI.md file.

## VSCode Extension Installation

1. Open VSCode
2. Go to Extensions (Cmd+Shift+X)
3. Search for "Markdown Preview Enhanced"
4. Install by Yiyi Wang

## Usage in Markdown

Once configured, you can use PlantUML diagrams in your markdown files:

````markdown
```plantuml
@startuml
Alice -> Bob: Hello
@enduml
```
````

The diagrams will render automatically in the markdown preview.

## Troubleshooting

### Java Not Found Error:
```bash
# Install Java if needed (macOS)
brew install openjdk

# Or download from Oracle
# https://www.oracle.com/java/technologies/downloads/
```

### Permission Issues:
```bash
chmod +x plantuml-official.jar
```

### Verify Installation:
```bash
java -version
java -jar plantuml-official.jar -version
```

## Current Project Status

✅ PlantUML.jar downloaded and ready
✅ UI.md contains PlantUML diagrams
✅ Ready for diagram generation