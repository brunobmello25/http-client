local dap = require("dap")

vim.keymap.set("n", "<M-m>", function()
	vim.cmd("Compile ./build.sh")
end, {})

local cconfig = {
	{
		name = "Debug Game (codelldb)",
		type = "codelldb",
		request = "launch",
		program = vim.fn.getcwd() .. "/data/app",
		cwd = vim.fn.getcwd() .. "/data",
		stopOnEntry = false,
	},
}

dap.configurations.c = cconfig
dap.configurations.cpp = cconfig
