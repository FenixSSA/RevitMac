using System;
using System.Diagnostics;
using System.Management.Automation;

static class Program
{
    static int Main()
    {
        Console.WriteLine("CLR " + Environment.Version + " Microsoft framework file " +
                          FileVersionInfo.GetVersionInfo(typeof(object).Assembly.Location).FileVersion);
        Console.WriteLine(typeof(PowerShell).Assembly.FullName);
        using (var shell = PowerShell.Create())
        {
            shell.AddScript("$PSVersionTable.PSVersion.ToString(); (Get-Acl -LiteralPath 'C:\\Windows').GetType().FullName");
            foreach (var result in shell.Invoke())
                Console.WriteLine(result);
            foreach (var error in shell.Streams.Error)
                Console.Error.WriteLine(error);
            return shell.HadErrors ? 1 : 0;
        }
    }
}
