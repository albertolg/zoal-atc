# Settings

The panel's **Settings** tab is where the plugin is configured. Open it from
**Plugins → zoal-atc → Toggle Panel** and choose **Settings**.

Nothing here is stored on the console. Every setting is a line in the plugin's
own configuration file, so it is remembered between flights and it works while
ATC is out of reach — which is when you are most likely to be changing it.

## Finding a setting

The sections are down the left and the settings of the chosen one are on the
right. Ten sections cover everything, so instead of scrolling past all of it
you scroll through one subject at a time.

Type in **Search settings** and the list on the right narrows to what matches,
grouped under the section each one belongs to — so you can see where a setting
lives without going to look for it. Search reads what a setting is called, what
it does, and words for it that are never written on the screen:

- **whisper** finds *Speech recognition › Model*
- **dark** or **night** finds *Appearance › Theme*
- **zoom** or **big** finds *HUD › Size*
- **kg** finds *Logbook › Fuel in*

![The Settings tab with *whisper* typed into the search field: one setting is found, listed under a Speech recognition heading with its Model row](images/panel-settings-search.png)

Choosing a section clears the search. Clearing the field by hand puts the
section you were on back.

## The sections

| Section | What is in it |
| --- | --- |
| **Connection** | The console the plugin dials, what this installation is known to it by, and the access token a private console asks for. |
| **Callsign** | The name ATC calls you, and group flight mode. |
| **Flight plan** | Your SimBrief pilot ID, and the plan imported from it. |
| **Voice** | The language controllers answer in, the voice your own calls are spoken in, and whether a clearance is read back for you. |
| **Speech recognition** | Which whisper model hears you, and whether it runs on the GPU or the CPU. |
| **HUD** | How the HUD is shown and arranged, what it says, how big it is, and where it sits on the screen. |
| **Appearance** | The theme, and when the callsign tags over other aircraft are drawn. |
| **Cockpit** | The taxi route lit in the cockpit once Ground has read it back. |
| **Logbook** | What the radio log keeps, and the fuel unit. |
| **Updates** | Whether a new version of the plugin is installed for you, or only announced. |

![The panel's Settings tab with the HUD section chosen: the sections down the left with HUD highlighted, and on the right each setting as a label with its control on the same line and its help underneath](images/panel-settings-hud.png)

## Settings that wait for the next start

Most take effect at once. Four are read when X-Plane starts, so changing one
shows from your next flight:

| Setting | What it needs a start for |
| --- | --- |
| *HUD › Size* | The HUD is drawn at that size from the moment it is created. |
| *Cockpit › Taxi lights* | The cockpit lights are placed once, at start. |
| *Cockpit › Pulse rate* | As above. |
| *Speech recognition › Model* | A larger model may first have to be downloaded, and the small one keeps hearing you until then. |

The whisper **device** is the exception among the speech settings: it applies
from your next call, not the next start.

## Updates

The plugin asks GitHub for its latest release when X-Plane starts, and every six
hours while it runs. When a newer one is out, the top of the panel says so, to
the left of the console's status: **New version v1.10.0**. Point at it for what
it means.

![The top of the panel with a chip reading New version v1.10.0 to the left of the console's status, and under it the explanation that pointing at the chip brings up](images/panel-update.png)

That is all it does unless you turn on *Updates › Install updates
automatically*. With it on, the new version is downloaded in the background and
put in place of the one you have — only the files that changed, each checked
before anything is replaced. Your flight is not interrupted: it goes on with the
version it started with, and the panel now reads **Restart to use v1.10.0**. The
next time X-Plane starts it loads the new version, and the panel says **Updated
to v1.10.0** for that session.

Your settings, your logbook and the speech models are left as they are. If a
download fails, nothing is changed and it is tried again at the next check.

With the setting off you can still update by hand: download the release and
replace the plugin folder, keeping its `logbook` folder, or use Skunkcrafts
Updater, which the plugin is set up for.

## Where they are kept

`Output/preferences/zoal_atc.cfg`, inside your X-Plane folder — one file for the
whole install, shared by every aircraft you load into it. The Settings tab
rewrites the line it changes and leaves the rest of the file alone, comments and
all, so editing the file by hand and using the tab are the same thing.

Two settings are worth knowing about in that file:

- **`url`** is where the plugin connects. It is not editable in the panel,
  because a console you run yourself is usually reached before the plugin can
  show you a form. Uncomment it and point it at your own console.
- **`client_id`** is what the console knows this installation by. The plugin
  writes one on the first run. **Delete the line and restart to get a new
  one** — which is what you want if you copied an X-Plane install and both
  copies are reporting the same aircraft.

Next: [Limitations](limitations.md).