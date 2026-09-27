"""Read-only check of required UI member ownership against the game's dump."""
import pathlib,re,sys
data=pathlib.Path(sys.argv[1]).read_text(encoding='utf-8')
blocks={}
for section in re.split(r'^// Namespace: ',data,flags=re.M)[1:]:
    ns=section.split('\n',1)[0].strip()
    m=re.search(r'^(?:public|internal|private|protected).*?\bclass ([\w.]+)(?:\s*:[^\n]*)?\s*// TypeDefIndex:',section,re.M)
    if m:blocks[(ns,m[1])]=section

checks={
('UnityEngine','RectTransformUtility'):['RectangleContainsScreenPoint'],
('TPS.Game.UI','TooltipSpawner'):['Reset','get_DisplayName','CursorOver'],
('UnityEngine','Time'):['get_frameCount'],
('TPS.Core','App'):['get_Instance','get_InputManager'],
('TPS.Core.Input','InputManager'):['GetMousePosition','get_Enabled','set_Enabled','Flush'],
('UnityEngine.InputSystem','Mouse'):['get_current'],
('UnityEngine.InputSystem','Keyboard'):['get_current'],
('UnityEngine.InputSystem','InputDevice'):['get_enabled'],
('UnityEngine.InputSystem','InputSystem'):['DisableDevice','EnableDevice'],
('TPS.Core.UI','UINavigationFocus'):['ForcePrimaryPress'],
('UnityEngine','Texture'):['set_filterMode','set_anisoLevel'],
('TPS.Core.Input','GraphicRaycasters'):['.ctor','Register','Unregister'],
('UnityEngine','GameObject'):['GetComponentsInChildren','AddComponent','SetActive','get_transform','.ctor','get_layer','set_layer','GetComponents','get_activeInHierarchy','get_activeSelf'],
('UnityEngine','Object'):['Destroy','get_name','op_Implicit','GetInstanceID'],
('UnityEngine','Component'):['get_gameObject','get_transform'],
('UnityEngine','Transform'):['SetParent','get_parent','set_localScale','set_localEulerAngles','SetAsFirstSibling','TransformPoint','InverseTransformPoint','get_childCount','GetChild','get_position','set_position'],
('UnityEngine','RectTransform'):['set_anchorMin','set_anchorMax','set_pivot','set_sizeDelta','set_anchoredPosition','get_rect','get_sizeDelta','get_anchoredPosition','get_pivot'],
('UnityEngine','Behaviour'):['get_isActiveAndEnabled'],
('UnityEngine','Canvas'):['get_renderMode','get_worldCamera','get_rootCanvas','ForceUpdateCanvases','get_sortingOrder','get_sortingLayerID','set_overrideSorting','set_sortingOrder','set_sortingLayerID'],
('UnityEngine','CanvasGroup'):['get_interactable','get_blocksRaycasts','get_ignoreParentGroups','set_interactable','set_blocksRaycasts','set_ignoreParentGroups'],
('UnityEngine.UI','Image'):['get_sprite','get_overrideSprite','set_sprite','set_type','set_pixelsPerUnitMultiplier','set_preserveAspect'],
('UnityEngine.UI','Graphic'):['set_color','get_color','set_raycastTarget','get_rectTransform','get_material','set_material'],
('UnityEngine.UI','Selectable'):['set_targetGraphic','set_interactable','IsInteractable','Select','get_interactable','get_currentSelectionState','set_transition'],
('UnityEngine.UI','Button'):['get_onClick'],
('UnityEngine.UI','Toggle'):['get_isOn','SetIsOnWithoutNotify','InternalToggle'],
('TMPro','TMP_InputField'):['set_textComponent','set_textViewport','set_characterLimit','set_lineType','get_onEndEdit','get_isFocused','SetTextWithoutNotify','ActivateInputField','set_caretPosition'],
('TMPro','TMP_Text'):['set_text','get_text','get_font','set_font','get_fontSharedMaterial','set_fontSharedMaterial','get_fontStyle','set_fontStyle','get_color','set_fontSize','set_alignment','set_color','set_raycastTarget'],
('UnityEngine.UI','Slider'):['SetValueWithoutNotify'],
('TPS.Game.UI','ItemColorPickerMenu'):['OnColorPicked'],
('TPS.Game.UI','WidgetColorPicker'):['UpdateReticle','UpdateValueGradient'],
('System','Delegate'):['CreateDelegate'],
}
fail=[];count=0
for key,names in checks.items():
    block=blocks.get(key)
    if block is None:
        matching=[(k,v) for k,v in blocks.items() if k[1]==key[1]]
        if len(matching)==1:
            actual,block=matching[0];print(f'Namespace correction: {key} -> {actual}')
        else:fail.append(f'missing class {key}');continue
    for name in names:
        # TMP text inherits raycastTarget from Graphic; explicitly check owner.
        owner=blocks[('UnityEngine.UI','Graphic')] if key==('TMPro','TMP_Text') and name=='set_raycastTarget' else block
        if not re.search(r'(?<!\w)'+re.escape(name)+r'\(',owner):fail.append(f'missing method {key}.{name}')
        count+=1
toggle=blocks[('UnityEngine.UI','Toggle')]
assert re.search(r'public Toggle.ToggleEvent onValueChanged;',toggle),'toggle event field missing'
assert 'get_onValueChanged(' not in toggle,'update toggle API assumptions'
assert 'GetComponentsInChildren(Type type, bool includeInactive)' in blocks[('UnityEngine','GameObject')]
if fail:raise SystemExit('\n'.join(fail))
print(f'PASS: {count} UI method declarations, toggle event field and GameObject component-search overload verified. Not a runtime UI test.')






