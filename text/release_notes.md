# StateS release notes

## StateS v. 0.5

### XXXX-XX-XX - v. 0.5

With 0.5, StateS is finally feature-complete for FSMs!
This does not mean it is stable yet: there are still many improvements in my TODO list that I intend to address before that.
But it should now contain all the features I intended to support for FSMs drawing and simulation.

**Warning: This version breaks save file compatibility!**

This version brings:
- Types! The long-awaited type system is now here. You are now able to use integers and booleans in addition to the existing bit vectors.
- Values affected to variables in actions can now be any equation constructed with the equation editor, instead of only a constant value.
- Added an auto-save mechanism. Now, if StateS crashes, on the next execution is should re-open an auto-saved machine. Auto-save period is 1 minute.
- Changed the icons for saving and loading. I hope that with the new art, it will be easier to immediately identify the button role.
- The image export dialog has be completely rewritten. It now offers more options, and the preview is faithful to the image actually exported.
- Selecting a state or a transition will now automatically display the relevant tab.
- Remember paths used for saving and image export from one session to anoter.
- Remember timeline detached state from one session to another.
- When StateS crashed, a log file should now be produced. Hopefully, it will allow to track down the crash cause.
- And many, many other small UI and under-the-hood improvements.

Also, VHDL export has been removed from this version.
It was in a bad state from the beginning anyway, and was never completed.
It may return in a future version but I prefer to remove it for now as in its current state, it was totally incompatible with the new types system.

## StateS v. 0.4

- 2026-01-11 - V 0.4.9 - Introduce a "memorized" property in variables. This change affects save files: files saved with a previous version will still be loaded, but fixes to the machine may be required. Fix transition selection shape disappearing after edits are made to the component. Allow deleting multiple states/transitions at once.
- 2025-06-21 - V 0.4.8 - Rewrote the variable editor and the equation editor.
- 2025-01-26 - V 0.4.7 - Remove all references to "signal" in favor of "variable". Add a visual marker to identify memorized actions ("M"). Allow to configure actions behavior in simulation.
- 2025-01-22 - V 0.4.6 - Fix the action box position not being updated when deleting actions. Fix selection shape of states and transition disapearing when an edition was done through the resource bar.
- 2025-01-02 - V 0.4.5 - Add increment/decrement actions. Many small enhancements to the graphical representation of the FSM. Many under-the-hood improvements. Moved from Qt 5 to Qt 6. Moved from SourceForge to GitHub.
- 2020-11-01 - V 0.4.4 - Retain the latest folders used for image and VHDL export; corrected Machine tab title; corrected machine name triggering edition mode erroneously; adding an initial state does not generate two undo events any more; many internal code reorganization.
- 2020-10-26 - V 0.4.3 - Corrected a crash and an incorrect behavior of the drawing tools toolbar. Reworked the UI classes hierarchy.
- 2020-10-11 - V 0.4.2 - Moved drawing tools to a toolbar so that they remain available regardless of the current tab.
- 2020-10-08 - V 0.4.1 - Corrected a crash when editing a transition condition.
- 2017-08-06 - V 0.4   - Undo is finally here!

## StateS v. 0.3

- 2017-05-20 - V 0.3.K - Finally corrected the annoying furtive popup on Windows; Enhanced zoom level and view position management, and save and restore them with machines.
- 2016-10-06 - V 0.3.J - Disable delete key when in simulation mode; Small UI enhancements.
- 2016-09-10 - V 0.3.I - Reworked action management to allow multiple actions on same signal (useful to allow different ranges actions); Allow action reordering; Small UI enhancements;
- 2016-08-07 - V 0.3.H - Reworked truth table display; Enhanced lists display; Added icons; Reworked some tabs display.
- 2016-07-26 - V 0.3.G - Small interface enhancements: toolbar placement, check user input values for correctness, signal lists management, graphic items selection.
- 2016-05-16 - V 0.3.F - Restored truth table feature (0.3.C regression); Corrected bug with tab key on signal creation.
- 2016-05-15 - V 0.3.E - Added a way to move condition position on a transition; Display errors encountered while loading file to user; Added control over ratio in image export; Better shape selection on scene.
- 2016-05-07 - V 0.3.D - Corrected image export display.
- 2016-05-06 - V 0.3.C - Small UI enhancements; Allow drag-and-dropping files on UI to load; Added export options.
- 2015-12-13 - V 0.3.B - VHDL export now correctly handles transition conditions; Began adressing output generation in VHDL export; More information from verifier tool.
- 2015-12-06 - V 0.3.A - Allowed actions kinds is now better handled + better rendering; Enhancments to range and bit adressing in signals; Allow constant definition in equation.
- 2015-11-15 - V 0.3.9 - Corrected machine color update on begin/end simulation; Moving a graphic element now sets unsaved mode; Can now set signal size and initial value at creation; Added a range adressing tool to act on specific bits from a vector; Added concatenation operator.
- 2015-11-01 - V 0.3.8 - Added explicit sorting for signals within each interface; Added hints on how to draw machine; Added machine naming; Image export now correctly place elements; Many small GUI improvements.
- 2015-06-07 - V 0.3.7 - Ressources bar labels are now set auto-wrap to avoid excessive minimal width of the bar; Corrected keyboard handeling on scene items.
- 2015-06-06 - V 0.3.6 - Restricted allowed characters in signals names; Signal creation/edition and state renaming now allows for cancel using button or escape key; Reorganized signal editor tab.
- 2015-06-01 - V 0.3.5 - Corrected issue with actions on transition being maintained.
- 2015-05-30 - V 0.3.4 - Extended export options to new image formats; Added machine external view.
- 2015-05-25 - V 0.3.3 - Added rubber band selection; Added ability to force state activation in simulation mode; wheel navigation improvement.
- 2015-05-14 - V 0.3.2 - Output delay from clock event is now facultative. Ctrl-S shortcut support. Better keyboard event handling. Cursor is back on simulaion timeline. Actions on initial state are now activated on reset.
- 2015-05-12 - V 0.3.1 - Bugfix: Action removal from states and transitions now working.
- 2015-04-12 - V 0.3   - (Internal) Moved to smart pointers for objects management, except for QWidgets; UI improvements.

## StateS v. 0.2

- 2015-03-13 - V 0.2.7 - Reorganized simulation, added auto step feature; Reorganized new FSM / clear FSM.
- 2015-03-07 - V 0.2.6 - Bugfix: Starting simulation no longer results in a crash when no inputs declared.
- 2015-02-20 - V 0.2.5 - Constants are now constant in truth tables.
- 2015-02-20 - V 0.2.4 - Added a verifier tool.
- 2015-02-19 - V 0.2.3 - Corrected errors on equation editor; Implemented truth tables.
- 2015-02-17 - V 0.2.2 - Added basic support for FSM export to VHDL (still no support for pulse actions on states and all actions on transitions).
- 2015-02-15 - V 0.2.1 - Added a selection window when multiple target states available in simulation.
- 2015-02-09 - V 0.2   - **Warning! Save files compatibility broken!** Added support for multiple bits signals, constants, signals initial value and equal/diff equations. Simulation input now has a real implementation instead of a list.

## StateS v. 0.1

- 2014-11-16 - V 0.1.7 - Added support for variable affectation, which allows to maintain variable state.
- 2014-11-16 - V 0.1.6 - Allow machine drawing using contextual menu.
- 2014-11-16 - V 0.1.5 - Variables state on conditions (color) now displayed independently for each variable instead of the whole transition.
- 2014-11-16 - V 0.1.4 - **Warning! Save files compatibility broken!** Added support for equations with more than two operands.
- 2014-11-14 - V 0.1.3 - Now allow dragging scene using middle mouse button.
- 2014-11-14 - V 0.1.2 - Added icons on buttons and custom cursor shapes for machine building.
- 2014-11-13 - V 0.1.1 - Rebuilt simulator tab. Added a hint for how to use inputs.
- 2014-11-11 - V 0.1   - Initial release.
