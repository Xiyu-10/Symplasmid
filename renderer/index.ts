let nextId = 0;

namespace symplasmid {
	export function ensureNamespace(namespaces: string[]) {
		let stack: any = globalThis;
		for (const ns of namespaces) {
			if (!stack[ns]) {
				stack[ns] = {};
			}
			stack = stack[ns];
		}
	}
	export function call(name: string, args: any[]) {
		return new Promise((resolve, reject) => {
			let id = nextId++;
			let l = (event: any) => {
				if (event.data.id == id) {
					if (event.data.error) {
						reject(event.data.error);
					} else resolve(event.data.retValue);
					(window as any).chrome.webview.removeEventListener("message", l);
				}
			};
			(window as any).chrome.webview.addEventListener("message", l);
			(window as any).chrome.webview.postMessage({
				type: "call",
				name,
				args,
				id,
			});
		});
	}
}

(window as any)["symplasmid"] = symplasmid;
