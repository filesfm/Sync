# Finds and clicks the Settings dialog's "Restart & Update" button, opened via the
# app's --showSettings flag. Matches by UI Automation AutomationId first (Qt sets this
# from QObject::objectName() on Windows), falling back to the button's visible name.
param(
    [int]$TimeoutSeconds = 60
)

Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes

$root = [System.Windows.Automation.AutomationElement]::RootElement
$byId = New-Object System.Windows.Automation.PropertyCondition(
    [System.Windows.Automation.AutomationElement]::AutomationIdProperty, "restartButton")
$byName = New-Object System.Windows.Automation.PropertyCondition(
    [System.Windows.Automation.AutomationElement]::NameProperty, "Restart & Update")

$deadline = (Get-Date).AddSeconds($TimeoutSeconds)
$button = $null
while ((Get-Date) -lt $deadline) {
    $button = $root.FindFirst([System.Windows.Automation.TreeScope]::Descendants, $byId)
    if ($null -eq $button) {
        $button = $root.FindFirst([System.Windows.Automation.TreeScope]::Descendants, $byName)
    }
    if ($null -ne $button) { break }
    Start-Sleep -Seconds 1
}

if ($null -eq $button) {
    Write-Error "restartButton not found within $TimeoutSeconds seconds"
    exit 1
}

$invoke = $button.GetCurrentPattern([System.Windows.Automation.InvokePattern]::Pattern)
$invoke.Invoke()
