local dap = require("dap")

vim.keymap.set("n", "<M-m>", function()
	vim.cmd("Compile bin/build.sh")
end, {})

vim.keymap.set("n", "<M-M>", function()
	vim.cmd("Compile bin/build.sh --build-platform")
end, {})

dap.configurations.odin = {
	{
		name = "Debug Game (codelldb)",
		type = "codelldb",
		request = "launch",
		program = vim.fn.getcwd() .. "/target/httpclient_linux",
		cwd = vim.fn.getcwd() .. "/target",
		stopOnEntry = false,
	},
}
