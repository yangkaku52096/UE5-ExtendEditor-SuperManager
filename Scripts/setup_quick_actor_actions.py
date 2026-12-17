"""Build or upgrade /SuperManager/WBP_QuickActorActions in UE 5.9.

Close the Designer and utility tab, then use Tools > Execute Python Script.
Only known layouts are upgraded. The Blueprint and Event Graph stay in place.
"""

import unreal


ASSET = "/SuperManager/WBP_QuickActorActions"
ROOT = "QuickActorActionsScroll"
CONTENT = "QuickActorActionsContent"
TRANSFORMS = "ActorTransformSections"
FLAT_CONTROLS = (
    "LinearSettingsView", "LinearDuplicateButton",
    "GridSettingsView", "GridDuplicateButton",
    "RandomSettingsView", "RandomizeButton",
)
GRID_TIP = "Repeat in the selected grid plane. The original occupies the first cell."


def binding_requirements(editor, blueprint):
    # Optional bindings permit an empty Blueprint, but the finished tool needs them all.
    requirements = {
        str(item.property_name): item
        for item in editor.get_bind_widget_requirements(blueprint)
        if not item.is_animation and item.declaring_class == unreal.QuickActorActionsWidget.static_class()
    }
    if not requirements:
        raise RuntimeError("No QuickActorActionsWidget bindings found. Check the Blueprint parent.")
    return requirements


def validate_bindings(requirements, missing_allowed=()):
    invalid = [name for name, item in requirements.items()
               if not item.is_correct_class and (item.is_bound or name not in missing_allowed)]
    if invalid:
        raise RuntimeError("Missing or incompatible controls: " + ", ".join(invalid))


def inspect_layout(editor, blueprint):
    if not isinstance(blueprint, unreal.WidgetBlueprint) or not isinstance(
            unreal.get_default_object(blueprint.get_blueprint_parent_class()), unreal.QuickActorActionsWidget):
        raise RuntimeError("Expected a Widget Blueprint derived from QuickActorActionsWidget.")

    # GetWidgets also lists unbound C++ properties with null widget pointers.
    widgets = {str(info.widget_name): info.widget for info in editor.get_widgets(blueprint).widgets if info.widget}
    bindings = binding_requirements(editor, blueprint)
    if not widgets:
        return "Ready", widgets, bindings

    root, main = widgets.get(ROOT), widgets.get(CONTENT)
    if (not isinstance(root, unreal.ScrollBox) or root.get_parent()
            or not isinstance(main, unreal.VerticalBox) or main.get_parent() != root
            or not isinstance(widgets.get("SelectionSection"), unreal.ExpandableArea)):
        raise RuntimeError("Unrecognized Designer layout. No changes made.")

    sections = ("DuplicationSection", "RandomizeSection")
    if all(isinstance(widgets.get(key), unreal.ExpandableArea) for key in sections):
        validate_bindings(bindings)
        return "Installed", widgets, bindings
    if any(key in widgets for key in (*sections, "ActorTransformGroups")):
        raise RuntimeError("Incomplete transform sections. No changes made.")

    flat = widgets.get(TRANSFORMS)
    if not flat:
        validate_bindings(bindings, FLAT_CONTROLS)
        if any(key in widgets for key in FLAT_CONTROLS):
            raise RuntimeError("Unexpected transform controls. No changes made.")
        return "Upgrade", widgets, bindings

    validate_bindings(bindings)
    if (not isinstance(flat, unreal.VerticalBox) or flat.get_parent() != main
            or tuple(child.get_name() for child in flat.get_all_children()) != FLAT_CONTROLS):
        raise RuntimeError("Customized transform layout. No changes made.")
    return "Regroup", widgets, bindings


def margin(x=0, y=0):
    return unreal.Margin(left=x, top=y, right=x, bottom=y)


def build_layout(blueprint, editor, state, widgets, bindings):
    def make(parent, widget_type, name, named_slot=None):
        if name in widgets:
            raise RuntimeError(f"Widget name already in use: {name}")
        if named_slot:
            info = editor.set_named_slot_content(blueprint, named_slot, widget_type, name, parent)
        else:
            info = editor.create_and_add_widget(blueprint, widget_type, name, parent)
        widget = info.widget
        if not widget or widget.get_name() != name:
            raise RuntimeError(f"Could not create widget with exact name {name}.")
        widgets[name] = widget
        if info.is_variable != (name in bindings):
            editor.toggle_widget_as_variable(blueprint, widget, name in bindings)
        return widget

    def line(parent, widget_type, name, padding=4):
        widget = make(parent, widget_type, name)
        widget.slot.set_padding(margin(0, padding))
        return widget

    def column(row, widget_type, name, weight):
        widget = make(row, widget_type, name)
        slot = widget.slot
        slot.set_size(unreal.SlateChildSize(value=weight, size_rule=unreal.SlateSizeRule.FILL))
        slot.set_vertical_alignment(unreal.VerticalAlignment.V_ALIGN_CENTER)
        slot.set_padding(margin(3, 0))
        return widget

    def label(text, value, size=10, justify=unreal.TextJustify.LEFT):
        text.set_text(value)
        font = text.get_editor_property("font")
        font.set_editor_property("size", size)
        text.set_font(font)
        text.set_editor_property("justification", justify)
        text.set_auto_wrap_text(True)

    def field(parent, key, title, widget_type, name):
        row = line(parent, unreal.HorizontalBox, key + "Row")
        label(column(row, unreal.TextBlock, key + "Label", 0.43), title)
        return column(row, widget_type, name, 0.57)

    def button(parent, name, caption, tooltip, weight=None):
        if weight is None:
            control = line(parent, unreal.EditorUtilityButton, name)
        else:
            control = column(parent, unreal.EditorUtilityButton, name, weight)
        control.set_tool_tip_text(tooltip)
        content = make(control, unreal.TextBlock, name + "Caption")
        label(content, caption, justify=unreal.TextJustify.CENTER)
        content.slot.set_horizontal_alignment(unreal.HorizontalAlignment.H_ALIGN_FILL)
        content.slot.set_padding(margin(5, 5))

    def section_body(parent, key):
        area = line(parent, unreal.ExpandableArea, key + "Section")
        label(make(area, unreal.TextBlock, key + "Header", "Header"), key, 11)
        body = make(area, unreal.VerticalBox, key + "Body", "Body")
        area.set_is_expanded(True)
        return body

    def transform_panel(parent, key, category, action, caption, tooltip):
        view = line(parent, unreal.DetailsView, key + "SettingsView")
        view.set_editor_property("categories_to_show", [unreal.Name(category)])
        view.set_editor_property("show_scroll_bar", False)
        button(parent, action + "Button", caption, tooltip)

    if state == "Ready":
        root = make(None, unreal.ScrollBox, ROOT)
        main = make(root, unreal.VerticalBox, CONTENT)
        main.slot.set_padding(margin(10, 8))
        label(line(main, unreal.TextBlock, "ActorActionsTitle", 6),
              "Quick Actor Actions", 15, unreal.TextJustify.CENTER)
        label(field(main, "Selected", "Selected Actors", unreal.TextBlock, "SelectedCountText"),
              "0", justify=unreal.TextJustify.RIGHT)

        body = section_body(main, "Selection")
        mode = field(body, "Mode", "Selection Mode", unreal.EditorUtilityComboBoxString, "SelectionModeCombo")
        mode.set_editor_property("default_options", ["Replace", "Add", "Remove"])
        mode.set_editor_property("selected_option", "Replace")
        mode.set_editor_property("font", widgets["SelectedLabel"].get_editor_property("font"))
        mode.set_tool_tip_text("Replace, add to, or remove from the current selection.")
        name = field(body, "Search", "Name", unreal.EditorUtilityEditableTextBox, "NameInput")
        name.set_hint_text("Actor label contains...")
        name.set_tool_tip_text("Edit the suggested name. Selecting actors in the level updates it.")
        button(body, "SelectByNameButton", "Select By Name", "Match actor labels, ignoring case.")

        line(body, unreal.Spacer, "ReferencesGap", 0).set_size(unreal.Vector2D(0, 8))
        label(field(body, "Reference", "Reference Actors", unreal.TextBlock, "ReferenceCountText"),
              "0 (Live)", justify=unreal.TextJustify.RIGHT)
        refs = line(body, unreal.HorizontalBox, "ReferenceButtons")
        button(refs, "CaptureReferencesButton", "Capture References",
               "Pin the selected actors for mesh and material matching.", 0.68)
        button(refs, "ClearReferencesButton", "Clear", "Use the current selection as references again.", 0.32)
        button(body, "SelectSameMeshButton", "Select Same Mesh",
               "Match any static mesh used by the reference actors.")
        button(body, "SelectSameMaterialButton", "Select Same Material",
               "Match a material or instance in any mesh slot.")

    if state == "Regroup":
        transforms = line(widgets[TRANSFORMS], unreal.VerticalBox, "ActorTransformGroups", 0)
    else:
        transforms = line(widgets[CONTENT], unreal.VerticalBox, TRANSFORMS, 0)
    duplication = section_body(transforms, "Duplication")
    randomize = section_body(transforms, "Randomize")
    if state == "Regroup":
        # MoveWidget retains the original widget and copies compatible slot properties.
        for key in FLAT_CONTROLS:
            target = randomize if key.startswith("Random") else duplication
            moved = editor.move_widget(blueprint, widgets[key], target)
            if moved.widget != widgets[key] or moved.widget.get_parent() != target:
                raise RuntimeError(f"Could not regroup {key}.")
        widgets["GridDuplicateButton"].set_tool_tip_text(GRID_TIP)
    else:
        transform_panel(duplication, "Linear", "Linear", "LinearDuplicate", "Linear Duplicate",
                        "Repeat the selection along a world axis or a custom step.")
        transform_panel(duplication, "Grid", "Grid", "GridDuplicate", "Grid Duplicate", GRID_TIP)
        transform_panel(randomize, "Random", "NoCategory", "Randomize", "Randomize Selected Actors",
                        "Apply the enabled offsets and scale factors to the current selection.")

    validate_bindings(binding_requirements(editor, blueprint))
    if not editor.compile_widget_blueprint(blueprint):
        raise RuntimeError("Blueprint compilation failed. Check the Output Log. The asset was not saved.")


def main():
    editor = unreal.get_editor_subsystem(unreal.WidgetBlueprintEditorSubsystem)
    blueprint = unreal.load_asset(ASSET)
    if not blueprint:
        raise RuntimeError(f"Widget Blueprint not found: {ASSET}")

    state, widgets, bindings = inspect_layout(editor, blueprint)
    if state == "Installed":
        unreal.log(f"{ASSET} already has a layout. Keeping all Designer edits.")
        return
    if unreal.EditorLoadingAndSavingUtils.is_package_dirty(blueprint.get_outermost()):
        raise RuntimeError("Save the Widget Blueprint before generating its layout.")

    with unreal.ScopedEditorTransaction("Build Quick Actor Actions layout"):
        build_layout(blueprint, editor, state, widgets, bindings)
    if not unreal.EditorAssetLibrary.save_loaded_asset(blueprint, only_if_is_dirty=False):
        raise RuntimeError(f"Could not save {ASSET}. Check asset permissions.")
    unreal.log(f"Layout ready. Run Editor Utility Widget on {ASSET}.")


if __name__ == "__main__":
    main()
