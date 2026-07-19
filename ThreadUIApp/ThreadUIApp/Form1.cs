namespace ThreadUIApp
{
    public partial class Welcome_form : Form
    {
        public Welcome_form()
        {
            InitializeComponent();
        }

        private void Form1_Load(object sender, EventArgs e)
        {

        }

        private void Button1_Click(object sender, EventArgs e)
        {
            Application.Exit();
        }

        private void Welcome_button_Click(object sender, EventArgs e)
        {
            HomeScreen home_screen = new HomeScreen();
            home_screen.Show();
            this.Hide();
        }
    }
}
