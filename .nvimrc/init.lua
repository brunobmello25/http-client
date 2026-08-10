local dap = require("dap")

vim.keymap.set("n", "<M-m>", function()
	vim.cmd("Compile ./build.sh")
end, {})

vim.keymap.set("n", "<M-M>", function()
	vim.cmd("Compile ./build.sh --build-platform")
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
