import AppKit
import WebKit

let sites = [("ChatGPT","https://chatgpt.com"),("Gemini","https://gemini.google.com"),
             ("Google Flow","https://labs.google/fx/tools/flow"),("Meta AI","https://www.meta.ai"),
             ("Claude","https://claude.ai"),("Grok","https://grok.com"),("Muse AI","https://muse.ai")]
let fm = FileManager.default
let downloads = fm.urls(for:.downloadsDirectory,in:.userDomainMask)[0]
let root = fm.urls(for:.applicationSupportDirectory,in:.userDomainMask)[0].appendingPathComponent("AIHubMac")
let palette = root.appendingPathComponent("palette.html")
let workload = root.appendingPathComponent("workload.html")
let studio = root.appendingPathComponent("studio.html")
let configFile = root.appendingPathComponent("accounts.json")
struct Profile: Codable {
    var id = UUID()
    var title: String
    var site: Int
    var custom:String? = nil
    var note:String? = nil
    var group:String? = nil
    var pinned:Bool? = nil
    var siteLabel:String {custom == nil ? sites[site].0:"自定义"}
    var address:URL? {
        guard sites.indices.contains(site),let url = URL(string:custom ?? sites[site].1),
              url.scheme?.lowercased() == "https",let host = url.host,!host.isEmpty,
              url.user == nil,url.password == nil else {return nil}
        return url
    }
}
func alert(_ text:String){
    let a = NSAlert()
    a.messageText = text
    a.runModal()
}
func label(_ value:String,_ size:CGFloat = 13) -> NSTextField {
    let v = NSTextField(labelWithString:value)
    v.font = .systemFont(ofSize:size,weight:.semibold)
    v.lineBreakMode = .byTruncatingTail
    return v
}
class Flipped:NSView {override var isFlipped:Bool {true}}
class Button:NSButton {
    var accent = false
    override func draw(_ dirtyRect:NSRect){
        let dark = effectiveAppearance.bestMatch(from:[.darkAqua,.aqua]) == .darkAqua
        let box = bounds.insetBy(dx:1,dy:2)
        let path = NSBezierPath(roundedRect:box,xRadius:9,yRadius:9)
        NSColor.black.withAlphaComponent(0.11).setFill()
        NSBezierPath(roundedRect:box.offsetBy(dx:0,dy:isFlipped ? 1:-1),xRadius:9,yRadius:9).fill()
        if accent {
            let from = NSColor(calibratedRed:0.27,green:0.32,blue:0.86,alpha:1)
            let to = NSColor(calibratedRed:0.51,green:0.29,blue:0.86,alpha:1)
            NSGradient(starting:from,ending:to)?.draw(in:path,angle:5)
        } else {
            (dark ? NSColor(calibratedWhite:0.19,alpha:1):NSColor.white).setFill();path.fill()
            NSColor.separatorColor.setStroke();path.stroke()
        }
        if isHighlighted {NSColor.black.withAlphaComponent(0.12).setFill();path.fill()}
        let paragraph = NSMutableParagraphStyle();paragraph.alignment = .center;paragraph.lineBreakMode = .byTruncatingTail
        let attrs:[NSAttributedString.Key:Any] = [.font:NSFont.systemFont(ofSize:13,weight:accent ? .semibold:.regular),
            .foregroundColor:accent ? NSColor.white:NSColor.labelColor,.paragraphStyle:paragraph]
        let t = title as NSString
        let height = ceil(t.size(withAttributes:attrs).height)
        t.draw(in:NSMakeRect(4,(bounds.height-height)/2,bounds.width-8,height+1),withAttributes:attrs)
    }
    var callback:(()->Void)?
    @objc func fireButton(){ callback?() }
    convenience init(_ title:String,_ callback:@escaping ()->Void){
        self.init(frame:.zero)
        self.title = title
        self.callback = callback
        bezelStyle = .rounded;isBordered = false
        target = self
        action = #selector(fireButton)
    }
}
class Hub:NSObject,NSApplicationDelegate,WKUIDelegate,WKNavigationDelegate,WKDownloadDelegate {
    var profiles = sites.indices.map{Profile(title:sites[$0].0,site:$0)}
    var views = [Int:WKWebView]()
    var slots = [0,1,2,3]
    var tools = false
    var toolKey = -1
    var toolURL:URL {toolKey == -3 ? palette : (toolKey == -2 ? workload : studio)}
    var window:NSWindow!
    var header = NSView()
    var panels = [NSView]()
    var choices = [NSPopUpButton]()
    var paneTimes = [NSTextField]()
    var clock = label("")
    var status = label("本地工作台")
    var popups = [NSWindow]()
    var shooting = false
    var shots = downloads
    let time = DateFormatter()
    func save(){
        do {try JSONEncoder().encode(profiles).write(to:configFile,options:.atomic)}
        catch {alert(error.localizedDescription)}
    }
    func applicationDidFinishLaunching(_ notification:Notification){
        do {
            try fm.createDirectory(at:root,withIntermediateDirectories:true)
            try Data(contentsOf:URL(fileURLWithPath:CommandLine.arguments[1])).write(to:studio,options:.atomic)
            try Data(contentsOf:URL(fileURLWithPath:CommandLine.arguments[2])).write(to:workload,options:.atomic)
            try Data(contentsOf:URL(fileURLWithPath:CommandLine.arguments[3])).write(to:palette,options:.atomic)
            if fm.fileExists(atPath:configFile.path) {
                let items = try JSONDecoder().decode([Profile].self,from:Data(contentsOf:configFile))
                guard items.count>=4 && Set(items.map{$0.id}).count == items.count && items.allSatisfy({$0.address != nil && $0.id.uuidString != "83CC3CB4-1943-4E31-90B8-65F944EF4ABA" && $0.id.uuidString != "B80526E9-0B56-4995-9D07-3A620DEF4980"}) else {
                    throw CocoaError(.fileReadCorruptFile)
                }
                profiles = items
            } else {save()}
        } catch {alert(error.localizedDescription);NSApp.terminate(nil);return}
        if let path = UserDefaults.standard.string(forKey:"shotPath"){shots = URL(fileURLWithPath:path)}
        let menu = NSMenu()
        let main = NSMenuItem()
        menu.addItem(main)
        main.submenu = NSMenu()
        main.submenu?.addItem(withTitle:"退出工作台",action:#selector(NSApplication.terminate(_:)),keyEquivalent:"q")
        let edit = NSMenuItem()
        menu.addItem(edit)
        edit.submenu = NSMenu(title:"编辑")
        for (t,a,k) in [("撤销","undo:","z"),("剪切","cut:","x"),("复制","copy:","c"),("粘贴","paste:","v"),("全选","selectAll:","a")]{
            edit.submenu?.addItem(withTitle:t,action:NSSelectorFromString(a),keyEquivalent:k)
        }
        NSApp.mainMenu = menu
        window = NSWindow(contentRect:NSMakeRect(0,0,1240,780),styleMask:[.titled,.resizable,.closable,.miniaturizable],backing:.buffered,defer:false)
        window.title = "AI聚合工作台   ·   Mac 0.5.4"
        window.isReleasedWhenClosed = false
        window.contentMinSize = NSSize(width:930,height:540)
        window.center()
        let content = window.contentView!
        content.addSubview(header)
        let pref = UserDefaults.standard
        if (1...10).contains(pref.integer(forKey:"mode")){mode = pref.integer(forKey:"mode")}
        if let prior = pref.array(forKey:"slots") as? [Int],prior.count==4,Set(prior).count==4,prior.allSatisfy({profiles.indices.contains($0)}){slots = prior}
        folded = pref.bool(forKey:"folded")
        time.locale = Locale(identifier:"zh_CN")
        time.dateFormat = "yyyy-MM-dd HH:mm:ss"
        clock.stringValue = "本地时间  " + time.string(from:Date())
        Timer.scheduledTimer(withTimeInterval:1,repeats:true){_ in
            self.clock.stringValue = "本地时间  " + self.time.string(from:Date())
            for stamp in self.paneTimes {stamp.stringValue = self.clock.stringValue}
        }
        content.addSubview(status)
        for j in 0..<4 {
            let v = NSView()
            v.wantsLayer = true
            v.layer?.cornerRadius = 9
            v.layer?.masksToBounds = true
            v.layer?.backgroundColor = NSColor.systemIndigo.withAlphaComponent(0.1).cgColor
            content.addSubview(v); panels.append(v)
            let choice = NSPopUpButton(frame:.zero,pullsDown:false)
            choice.tag = j;choice.target = self;choice.action = #selector(selectProfile(_:))
            choices.append(choice);v.addSubview(choice)
            let stamp = label(clock.stringValue,12)
            stamp.alignment = .right
            stamp.textColor = .secondaryLabelColor
            paneTimes.append(stamp);v.addSubview(stamp)
            let buttons = [Button("‹"){self.current(j).goBack()},Button("›"){self.current(j).goForward()},
                Button("↻"){self.current(j).reload()},Button("静"){self.mute(j)},
                Button("截"){self.capture(j)},Button("＋"){self.focus = j;self.zoom = self.zoom == nil ? j:nil;self.layout()},
                Button("×"){self.closePane(j)},Button("Chrome"){self.external(j)}]
            for (k,b) in buttons.enumerated() {b.tag = k;v.addSubview(b)}
        }
        reloadChoices()
        NotificationCenter.default.addObserver(forName:NSWindow.didResizeNotification,object:window,queue:.main){_ in self.layout()}
        layout()
        window.makeKeyAndOrderFront(nil)
        NSApp.activate(ignoringOtherApps:true)
    }
    func applicationShouldTerminateAfterLastWindowClosed(_ sender:NSApplication)->Bool {true}
    func folder(){
        let p = NSOpenPanel();p.canChooseFiles = false;p.canChooseDirectories = true;p.canCreateDirectories = true
        if p.runModal() == .OK,let u = p.url {shots = u;UserDefaults.standard.set(u.path,forKey:"shotPath");status.stringValue = u.path}
    }
    func external(_ j:Int){
        guard let app = NSWorkspace.shared.urlForApplication(withBundleIdentifier:"com.google.Chrome") else {alert("未找到 Google Chrome");return}
        let url = tools ? toolURL : profiles[slots[j]].address!
        NSWorkspace.shared.open([url],withApplicationAt:app,configuration:NSWorkspace.OpenConfiguration()){_,e in if let e = e {DispatchQueue.main.async{alert(e.localizedDescription)}}}
    }
    func addAccount(_ existing:Int? = nil){
        let a = NSAlert();a.messageText = existing == nil ? "新增独立账号":"编辑账号"
        a.informativeText = "登录仅在官网完成。名称、备注与地址保存在本机，请勿填写密码或令牌。"
        let v = NSView(frame:NSMakeRect(0,0,350,178))
        let list = NSPopUpButton(frame:NSMakeRect(0,150,350,27),pullsDown:false)
        list.addItems(withTitles:sites.map{$0.0}+["自定义网站"])
        v.addSubview(list)
        func entry(_ y:CGFloat,_ prompt:String)->NSTextField{
            let f = NSTextField(frame:NSMakeRect(0,y,350,27));f.placeholderString = prompt;v.addSubview(f);return f
        }
        let name = entry(114,"账号名称"),url = entry(78,"自定义网站的 HTTPS 网址")
        let note = entry(42,"备注"),group = entry(6,"分组")
        if let i = existing {
            let item = profiles[i]
            name.stringValue = item.title;note.stringValue = item.note ?? "";group.stringValue = item.group ?? ""
            list.selectItem(at:item.custom == nil ? item.site:sites.count)
            url.stringValue = item.address?.absoluteString ?? "";list.isEnabled = false;url.isEditable = false
        }
        a.accessoryView = v
        a.addButton(withTitle:existing == nil ? "添加到第一格":"保存");a.addButton(withTitle:"取消")
        guard a.runModal() == .alertFirstButtonReturn else {return}
        let choice = list.indexOfSelectedItem
        var item = existing.map{profiles[$0]} ?? Profile(title:"",site:choice == sites.count ? 0:choice)
        if existing == nil && choice == sites.count {item.custom = url.stringValue.trimmingCharacters(in:.whitespacesAndNewlines)}
        guard item.address != nil else {alert("请选择平台或填写有效的 HTTPS 地址");return}
        let title = name.stringValue.trimmingCharacters(in:.whitespacesAndNewlines)
        item.title = title.isEmpty ? item.siteLabel+" "+String(profiles.count+1):title
        item.note = note.stringValue;item.group = group.stringValue
        if let i = existing {profiles[i] = item;save();reloadChoices();layout()}
        else {profiles.append(item);save();zoom = nil;reloadChoices();activate(profiles.count-1,0)}
    }
    func reloadChoices(){
        for c in choices {c.removeAllItems();for (i,p) in profiles.enumerated(){c.addItem(withTitle:"\(i+1)  "+p.title)}}
    }
    @objc func selectProfile(_ sender:NSPopUpButton){
        let j = sender.tag, i = sender.indexOfSelectedItem
        activate(i,j)
    }
    func current(_ j:Int)->WKWebView{
        let i = tools ? toolKey : slots[j]
        if let w = views[i]{return w}
        let cfg = WKWebViewConfiguration()
        if i>=0 {cfg.websiteDataStore = WKWebsiteDataStore(forIdentifier:profiles[i].id)}
        if i == -2, let key = UUID(uuidString:"83CC3CB4-1943-4E31-90B8-65F944EF4ABA") {
            cfg.websiteDataStore = WKWebsiteDataStore(forIdentifier:key)
        }
        if i == -3, let key = UUID(uuidString:"B80526E9-0B56-4995-9D07-3A620DEF4980"){
            cfg.websiteDataStore = WKWebsiteDataStore(forIdentifier:key)
        }
        let w = WKWebView(frame:.zero,configuration:cfg)
        w.uiDelegate = self;w.navigationDelegate = self
        views[i] = w
        if i<0 {w.loadFileURL(toolURL,allowingReadAccessTo:toolURL)}
        else {w.load(URLRequest(url:profiles[i].address!))}
        return w
    }
    var mode = 4
    var focus = 0
    var firstTab = 0
    var zoom:Int?
    var folded = false
    var quiet = Set<Int>()
    var closed = Set<Int>()
    var lastScroll:CGFloat = 0
    var rail:NSScrollView?
    let modes = ["单屏","左右双屏","上下双屏","四宫格","左大右二","上大下二","三列","左大右三","左三右大","上大下三"]
    var count:Int { [1,2,2,4,3,3,3,4,4,4][mode-1] }
    var displayed:[Int] { tools ? [0] : (zoom.map{[$0]} ?? Array(0..<count)) }
    var downloadFolder:URL {
        if let path = UserDefaults.standard.string(forKey:"downloadFolder"){return URL(fileURLWithPath:path)}
        return downloads
    }
    func activate(_ i:Int,_ at:Int){
        tools = false;focus = at;closed.remove(i)
        if let k = slots.firstIndex(of:i){slots.swapAt(at,k)}else{slots[at] = i}
        if zoom != nil {zoom = at}
        layout()
    }
    func showTool(_ key:Int){toolKey = key;tools = true;layout()}
    var ordered:[Int] {
        profiles.indices.filter{profiles[$0].pinned == true} + profiles.indices.filter{profiles[$0].pinned != true}
    }
    func manage(){
        let a = NSAlert();a.messageText = "账号管理"
        let v = NSView(frame:NSMakeRect(0,0,365,76))
        let list = NSPopUpButton(frame:NSMakeRect(0,0,365,29),pullsDown:false)
        let search = NSSearchField(frame:NSMakeRect(0,39,365,28))
        search.placeholderString = "搜索名称、平台、分组、备注"
        let order = ordered
        func filterList(){
            list.removeAllItems()
            for i in order {
                let p = self.profiles[i]
                let text = [p.title,p.siteLabel,p.group ?? "",p.note ?? ""].joined(separator:"   ")
                if !search.stringValue.isEmpty && !text.localizedCaseInsensitiveContains(search.stringValue){continue}
                list.addItem(withTitle:(p.pinned == true ? "★ ":"")+String(i+1)+"   "+text)
                list.item(at:list.numberOfItems-1)?.tag = i
            }
        }
        filterList();list.selectItem(withTag:slots[focus])
        let watch = NotificationCenter.default.addObserver(forName:NSControl.textDidChangeNotification,object:search,queue:.main){_ in filterList()}
        v.addSubview(search);v.addSubview(list);a.accessoryView = v
        for k in ["打开","＋ 新增","编辑","切换置顶","取消"]{a.addButton(withTitle:k)}
        let action = a.runModal()
        NotificationCenter.default.removeObserver(watch)
        if action == .alertSecondButtonReturn {addAccount();return}
        guard let i = list.selectedItem?.tag,profiles.indices.contains(i) else {return}
        if action == .alertFirstButtonReturn {activate(i,focus)}
        if action == .alertThirdButtonReturn {addAccount(i)}
        if action.rawValue == 1003 {let next = !(profiles[i].pinned ?? false);profiles[i].pinned = next;save();firstTab = 0;layout()}
    }
    func downloadCenter(){
        let url = downloadFolder
        let a = NSAlert();a.messageText = "下载中心";a.informativeText = url.path
        let keys:Set<URLResourceKey> = [.contentModificationDateKey,.isRegularFileKey]
        let all = (try? fm.contentsOfDirectory(at:url,includingPropertiesForKeys:Array(keys),options:.skipsHiddenFiles)) ?? []
        let files = all.compactMap{ u -> (URL,Date)? in
            guard let meta = try? u.resourceValues(forKeys:keys),meta.isRegularFile == true else {return nil}
            return (u,meta.contentModificationDate ?? Date.distantPast)
        }.sorted{$0.1 > $1.1}.prefix(1024)
        let list = NSPopUpButton(frame:NSMakeRect(0,0,380,28),pullsDown:false)
        for entry in files {list.addItem(withTitle:entry.0.lastPathComponent)}
        a.accessoryView = list
        for k in ["在访达中显示","更改目录","打开文件夹","取消"]{a.addButton(withTitle:k)}
        let choice = a.runModal()
        if choice == .alertFirstButtonReturn && list.indexOfSelectedItem>=0 {
            NSWorkspace.shared.activateFileViewerSelecting([files[list.indexOfSelectedItem].0])
        } else if choice == .alertSecondButtonReturn {
            let panel = NSOpenPanel();panel.canChooseDirectories = true;panel.canChooseFiles = false;panel.canCreateDirectories = true
            if panel.runModal() == .OK,let folder = panel.url {UserDefaults.standard.set(folder.path,forKey:"downloadFolder")}
        } else if choice == .alertThirdButtonReturn || choice == .alertFirstButtonReturn {NSWorkspace.shared.open(url)}
    }
    func refreshMute(_ w:WKWebView,_ enabled:Bool){
        let enter = """
        if (!globalThis.hubMute) {
          const saved=new Map();
          const sync=()=>document.querySelectorAll('video,audio').forEach(e=>{
            if(!saved.has(e))saved.set(e,e.muted);
            e.muted=true;
          });
          const m=new MutationObserver(sync);m.observe(document,{subtree:true,childList:true});
          document.addEventListener('play',sync,true);sync();
          globalThis.hubMute=()=>{m.disconnect();document.removeEventListener('play',sync,true);for(const [e,v] of saved)e.muted=v;delete globalThis.hubMute};
        }
        """
        w.evaluateJavaScript(enabled ? enter : "globalThis.hubMute?.()",in:nil,in:WKContentWorld.defaultClient,completionHandler:nil)
    }
    func webView(_ webView:WKWebView,didFinish navigation:WKNavigation!){
        if let key = views.first(where:{$0.value === webView})?.key,quiet.contains(key){refreshMute(webView,true)}
    }
    func mute(_ j:Int){
        let i = slots[j]
        if quiet.contains(i){quiet.remove(i)}else{quiet.insert(i)}
        refreshMute(current(j),quiet.contains(i));layout()
    }
    func closePane(_ j:Int){
        let i = slots[j]
        if closed.contains(i){closed.remove(i);layout();return}
        let a = NSAlert();a.messageText = "关闭 \(profiles[i].title)？"
        a.informativeText = "可能中断当前生成或下载。登录资料将保留。"
        a.addButton(withTitle:"取消");a.addButton(withTitle:"关闭")
        guard a.runModal() == .alertSecondButtonReturn else{return}
        views[i]?.stopLoading();views[i]?.removeFromSuperview();views[i] = nil;quiet.remove(i);closed.insert(i);layout()
    }
    @objc func changeLayout(_ sender:NSPopUpButton){
        mode = sender.indexOfSelectedItem+1;zoom = nil;focus = 0;tools = false;layout()
    }
    func drawShell(_ size:NSSize){
        if let scroll = rail {lastScroll = scroll.contentView.bounds.origin.y}
        rail = nil
        for v in header.subviews {v.removeFromSuperview()}
        let w = size.width,h = size.height
        let dark = window.effectiveAppearance.bestMatch(from:[.darkAqua,.aqua]) == .darkAqua
        window.backgroundColor = dark ? NSColor(calibratedWhite:0.105,alpha:1):NSColor(calibratedRed:0.95,green:0.96,blue:0.99,alpha:1)
        header.frame = NSMakeRect(0,0,w,h)
        func put(_ v:NSView,_ x:CGFloat,_ y:CGFloat,_ width:CGFloat,_ height:CGFloat){
            v.frame = NSMakeRect(x,y,width,height);header.addSubview(v)
        }
        func btn(_ t:String,_ x:CGFloat,_ y:CGFloat,_ width:CGFloat,_ active:Bool,_ fn:@escaping ()->Void){
            let b = Button(t,fn);b.accent = active;put(b,x,y,width,34)
        }
        let icon = NSImageView()
        icon.image = NSImage(contentsOfFile:CommandLine.arguments[4])
        put(icon,12,h-45,34,34);put(label("AI聚合工作台",16),53,h-41,113,24)
        let y = h-45
        btn("工作台",170,y,68,!tools){self.tools = false;self.layout()}
        btn("账号管理",245,y,82,false){self.manage()}
        btn("✦ 创作工具",334,y,103,tools && toolKey == -1){self.showTool(-1)}
        let narrow = w<1140
        btn("工作量计算器",narrow ? 50:444,narrow ? h-91:y,118,tools && toolKey == -2){self.showTool(-2)}
        btn("配色生成器",narrow ? 175:569,narrow ? h-91:y,110,tools && toolKey == -3){self.showTool(-3)}
        put(clock,w-417,h-41,239,24)
        btn("整窗截图",w-173,y,86,true){self.capture(nil)}
        btn(dark ? "浅色":"深色",w-80,y,68,false){
            let appearance = NSAppearance(named:dark ? .aqua:.darkAqua)
            NSApp.appearance = appearance;self.window.appearance = appearance;self.layout()
        }
        let start:CGFloat = narrow ? 292:50
        let visible = max(1,Int((w-start-50)/112))
        firstTab = max(0,min(firstTab,profiles.count-visible))
        btn("‹",10,h-91,33,false){self.firstTab -= 1;self.layout()}
        btn("›",w-43,h-91,33,false){self.firstTab += 1;self.layout()}
        let order = ordered
        for pos in firstTab..<min(profiles.count,firstTab+visible){
            let i = order[pos]
            btn(profiles[i].title,start+112*CGFloat(pos-firstTab),h-91,106,!tools && slots[focus]==i){self.activate(i,self.focus)}
        }
        if !tools && !folded {
            btn("＋  新增独立账号",10,h-142,197,true){self.addAccount()}
            let scroll = NSScrollView()
            scroll.drawsBackground = false;scroll.hasVerticalScroller = true;scroll.autohidesScrollers = true
            put(scroll,10,49,202,h-198)
            let doc = Flipped(frame:NSMakeRect(0,0,185,CGFloat(profiles.count*57)))
            scroll.documentView = doc
            for (pos,i) in order.enumerated(){
                let p = profiles[i]
                let name = (views[i] == nil ? "○   ":"●   ")+(p.pinned == true ? "★ ":"")+p.title
                let b = Button(name){self.activate(i,self.focus)}
                b.accent = slots[focus]==i;b.frame = NSMakeRect(0,CGFloat(pos*57),185,50);doc.addSubview(b)
                b.toolTip = views[i] == nil ? "未打开":"运行中"
            }
            scroll.contentView.scroll(to:NSPoint(x:0,y:min(lastScroll,max(0,doc.frame.height-scroll.frame.height))))
            rail = scroll
        }
        if tools {
            btn("返回工作台",10,7,115,false){self.tools = false;self.layout()}
            btn("用 Chrome 打开",132,7,145,false){self.external(0)}
        } else {
            btn(folded ? "展开 ›":"‹ 收起",10,7,78,false){self.folded.toggle();self.layout()}
            let menu = NSPopUpButton(frame:.zero,pullsDown:false)
            menu.addItems(withTitles:modes);menu.selectItem(at:mode-1);menu.target = self;menu.action = #selector(changeLayout(_:))
            put(menu,94,9,119,29)
            btn("固定",218,7,65,false){self.zoom = nil;self.layout()}
        }
        if !tools {btn("Chrome ↗",290,7,92,false){self.external(self.focus)}}
        put(status,tools ? 293:392,13,w-(tools ? 515:614),21)
        btn("截图目录",w-213,7,96,false){self.folder()}
        btn("下载中心",w-110,7,99,false){self.downloadCenter()}
    }
    func paneRect(_ j:Int,_ area:NSRect)->NSRect{
        if tools || zoom != nil {return area}
        func cell(_ col:Int,_ row:Int,_ cols:Int,_ rows:Int)->NSRect{
            let width = (area.width+8)/CGFloat(cols),height = (area.height+8)/CGFloat(rows)
            return NSMakeRect(area.minX+width*CGFloat(col),area.maxY-height*CGFloat(row+1)+8,width-8,height-8)
        }
        switch mode {
        case 2:return cell(j,0,2,1)
        case 3:return cell(0,j,1,2)
        case 4:return cell(j%2,j/2,2,2)
        case 5:return j==0 ? cell(0,0,2,1):cell(1,j-1,2,2)
        case 6:return j==0 ? cell(0,0,1,2):cell(j-1,1,2,2)
        case 7:return cell(j,0,3,1)
        case 8:return j==0 ? cell(0,0,2,1):cell(1,j-1,2,3)
        case 9:return j==0 ? cell(1,0,2,1):cell(0,j-1,2,3)
        case 10:return j==0 ? cell(0,0,1,2):cell(j-1,1,3,2)
        default:return area
        }
    }
    func layout(){
        let bounds = window.contentView!.bounds
        let x:CGFloat = folded || tools ? 10:220
        let area = NSMakeRect(x,48,bounds.width-x-10,bounds.height-150)
        let active = displayed
        for (key,v) in views {
            if (tools ? (key != toolKey) : !active.contains(where:{slots[$0]==key})) {v.removeFromSuperview()}
        }
        for j in 0..<4 {
            let p = panels[j];p.isHidden = !active.contains(j)
            if p.isHidden {continue}
            p.frame = paneRect(j,area)
            let w = p.bounds.width
            let compact = w < 545
            let short = w < 382
            let y = p.bounds.height-36
            let gap:CGFloat = compact ? 0:196
            let buttons = p.subviews.compactMap{$0 as? Button}.sorted{$0.tag<$1.tag}
            let off = !tools && closed.contains(slots[j])
            let keys = tools ? [0,1,2,4,7] : (off ? [6] : (short ? [3,4,5,6]:[0,1,2,3,4,5,6]))
            let total = CGFloat(keys.count)*32+(tools ? 39:0)
            var cursor = w-total-6-gap
            choices[j].frame = NSMakeRect(5,y,cursor-10,28)
            choices[j].selectItem(at:slots[j]);choices[j].isHidden = tools
            for b in buttons {
                let k = b.tag
                b.isHidden = !keys.contains(k)
                if b.isHidden {continue}
                if k==4 {cursor += gap}
                if k==3 {b.title = quiet.contains(slots[j]) ? "开":"静"}
                if k==5 {b.title = zoom==nil ? "＋":"－"}
                if k==6 {b.title = off ? "↻":"×"}
                let bw:CGFloat = k==7 ? 71:32
                b.frame = NSMakeRect(cursor,y,bw-3,28);cursor += bw
            }
            paneTimes[j].frame = NSMakeRect(compact ? w-210:w-(tools ? 305:297),compact ? y-20:y+3,compact ? 202:190,20)
            if off {continue}
            let web = current(j)
            if web.superview !== p {web.removeFromSuperview();p.addSubview(web)}
            web.frame = NSMakeRect(0,0,w,y-(compact ? 23:4))
        }
        drawShell(bounds.size)
        let pref = UserDefaults.standard
        pref.set(mode,forKey:"mode");pref.set(folded,forKey:"folded");pref.set(slots,forKey:"slots")
    }
    func capture(_ j:Int?){
        if shooting {return}
        shooting = true
        let date = Date()
        let caption = (tools ? (toolKey == -3 ? "配色生成器" : (toolKey == -2 ? "工作量计算器":"创作工具")) : profiles[slots[j ?? 0]].title)
        let content = window.contentView!
        let bounds = content.bounds
        let indices = (j.map{[$0]} ?? displayed).filter{tools || !closed.contains(slots[$0])}
        var images = [(NSImage,NSRect)]()
        var background:NSImage?
        if j == nil {
            guard let rep = content.bitmapImageRepForCachingDisplay(in:bounds) else {shooting = false;return}
            content.cacheDisplay(in:bounds,to:rep)
            let base = NSImage(size:bounds.size);base.addRepresentation(rep);background = base
        }
        let targets = indices.map{current($0)}
        let rects = targets.map{$0.convert($0.bounds,to:content)}
        func step(_ i:Int){
            if i<targets.count{
                targets[i].takeSnapshot(with:nil){image,_ in
                    guard let image = image else {self.shooting = false;alert("网页截图失败，请稍后重试");return}
                    images.append((image,rects[i]))
                    step(i+1)
                }
                return
            }
            defer {self.shooting = false}
            let output:NSImage
            if let base = background {
                output = NSImage(size:bounds.size);output.lockFocus()
                base.draw(in:bounds)
                for (im,r) in images {im.draw(in:r)}
                output.unlockFocus()
            } else {
                let shot = images[0].0
                let pixels = shot.representations.first
                let w = CGFloat(pixels?.pixelsWide ?? Int(shot.size.width))
                let h = CGFloat(pixels?.pixelsHigh ?? Int(shot.size.height))
                let scale = max(1,w/max(1,shot.size.width))
                guard let rep = NSBitmapImageRep(bitmapDataPlanes:nil,pixelsWide:Int(w),pixelsHigh:Int(h+36*scale),bitsPerSample:8,samplesPerPixel:4,hasAlpha:true,isPlanar:false,colorSpaceName:.deviceRGB,bytesPerRow:0,bitsPerPixel:0),
                      let graphics = NSGraphicsContext(bitmapImageRep:rep) else {alert("无法创建截图");return}
                NSGraphicsContext.saveGraphicsState()
                NSGraphicsContext.current = graphics
                NSColor.white.setFill();NSBezierPath(rect:NSMakeRect(0,h,w,36*scale)).fill()
                shot.draw(in:NSMakeRect(0,0,w,h))
                let attr:[NSAttributedString.Key:Any] = [.font:NSFont.systemFont(ofSize:13*scale,weight:.medium),.foregroundColor:NSColor.black]
                let local = ("本地时间  "+self.time.string(from:date)) as NSString
                let left = w-local.size(withAttributes:attr).width-12*scale
                local.draw(at:NSMakePoint(left,h+10*scale),withAttributes:attr)
                (caption as NSString).draw(in:NSMakeRect(12*scale,h+8*scale,max(0,left-24*scale),18*scale),withAttributes:attr)
                NSGraphicsContext.restoreGraphicsState()
                output = NSImage(size:rep.size);output.addRepresentation(rep)
            }
            let df = DateFormatter();df.dateFormat = "yyyyMMdd_HHmmss_SSS"
            let name = (j.map{"分屏\($0+1)"} ?? "工作台")+"_"+df.string(from:date)+".png"
            let url = self.shots.appendingPathComponent(name)
            guard let data = output.tiffRepresentation,let png = NSBitmapImageRep(data:data)?.representation(using:.png,properties:[:]) else {alert("无法编码 PNG");return}
            do {try png.write(to:url,options:.withoutOverwriting);self.status.stringValue = "已保存  "+url.path}
            catch {alert(error.localizedDescription)}
        }
        step(0)
    }
    func webView(_ webView:WKWebView,printFrame frame:WKFrameInfo) {
        if webView === views[-2] {
            let operation:NSPrintOperation? = webView.printOperation(with:NSPrintInfo.shared)
            operation?.run()
        }
    }
    func webView(_ webView:WKWebView,runOpenPanelWith parameters:WKOpenPanelParameters,initiatedByFrame frame:WKFrameInfo,completionHandler:@escaping ([URL]?)->Void){
        let p = NSOpenPanel();p.allowsMultipleSelection = parameters.allowsMultipleSelection
        completionHandler(p.runModal() == .OK ? p.urls : nil)
    }
    func webView(_ webView:WKWebView,runJavaScriptConfirmPanelWithMessage message:String,initiatedByFrame frame:WKFrameInfo,completionHandler:@escaping (Bool)->Void){
        let a = NSAlert();a.messageText = message;a.addButton(withTitle:"确认");a.addButton(withTitle:"取消")
        completionHandler(a.runModal() == .alertFirstButtonReturn)
    }
    func webView(_ webView:WKWebView,runJavaScriptAlertPanelWithMessage message:String,initiatedByFrame frame:WKFrameInfo,completionHandler:@escaping ()->Void){alert(message);completionHandler()}
    func webView(_ webView:WKWebView,createWebViewWith configuration:WKWebViewConfiguration,for action:WKNavigationAction,windowFeatures:WKWindowFeatures)->WKWebView?{
        guard action.targetFrame == nil else{return nil}
        let p = NSWindow(contentRect:NSMakeRect(0,0,660,700),styleMask:[.titled,.resizable,.closable],backing:.buffered,defer:false)
        let v = WKWebView(frame:p.contentView!.bounds,configuration:configuration)
        v.uiDelegate = self;v.navigationDelegate = self;p.isReleasedWhenClosed = false
        p.contentView = v;p.center();popups.append(p);p.makeKeyAndOrderFront(nil);return v
    }
    func webViewDidClose(_ webView:WKWebView){if let p = webView.window,p !== window {p.close();popups.removeAll{$0 === p}}}
    func webView(_ webView:WKWebView,decidePolicyFor action:WKNavigationAction,decisionHandler:@escaping (WKNavigationActionPolicy)->Void){
        if let target = action.request.url, target.isFileURL,
           !((webView === views[-1] && target.standardizedFileURL.path == studio.standardizedFileURL.path) ||
             (webView === views[-2] && target.standardizedFileURL.path == workload.standardizedFileURL.path) ||
             (webView === views[-3] && target.standardizedFileURL.path == palette.standardizedFileURL.path)) {
            decisionHandler(.cancel);return
        }
        decisionHandler(action.shouldPerformDownload ? .download : .allow)
    }
    func webView(_ webView:WKWebView,decidePolicyFor response:WKNavigationResponse,decisionHandler:@escaping (WKNavigationResponsePolicy)->Void){
        let disp = (response.response as? HTTPURLResponse)?.value(forHTTPHeaderField:"Content-Disposition") ?? ""
        decisionHandler(!response.canShowMIMEType || disp.lowercased().hasPrefix("attachment") ? .download : .allow)
    }
    func webView(_ webView:WKWebView,navigationAction:WKNavigationAction,didBecome download:WKDownload){download.delegate = self}
    func webView(_ webView:WKWebView,navigationResponse:WKNavigationResponse,didBecome download:WKDownload){download.delegate = self}
    func download(_ download:WKDownload,decideDestinationUsing response:URLResponse,suggestedFilename:String,completionHandler:@escaping (URL?)->Void){
        let name = (suggestedFilename as NSString).lastPathComponent
        guard !["",".","..","/"].contains(name),
              name.rangeOfCharacter(from:.controlCharacters) == nil,
              !name.contains(":"),!name.contains("\\"),
              !name.unicodeScalars.contains(where:{(0x202A...0x202E).contains($0.value) || (0x2066...0x2069).contains($0.value)}) else {completionHandler(nil);return}
        var url = downloadFolder.appendingPathComponent(name)
        if fm.fileExists(atPath:url.path){url = downloadFolder.appendingPathComponent(UUID().uuidString+"-"+name)}
        completionHandler(url)
    }
    func downloadDidFinish(_ download:WKDownload){status.stringValue = "已保存至下载文件夹"}
    func download(_ download:WKDownload,didFailWithError error:Error,resumeData:Data?){status.stringValue = error.localizedDescription}
}
let app = NSApplication.shared
let hub = Hub()
app.setActivationPolicy(.regular)
app.delegate = hub
app.run()
