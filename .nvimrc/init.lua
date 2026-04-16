local dap = require("dap")

vim.keymap.set("n", "<M-m>", function()
	vim.cmd("Compile bin/build.sh")
end, {})

dap.configurations.odin = {
	{
		name = "Debug Game (codelldb)",
		type = "codelldb",
		request = "launch",
		program = vim.fn.getcwd() .. "/target/app",
		cwd = vim.fn.getcwd() .. "/target",
		stopOnEntry = false,
	},
}
