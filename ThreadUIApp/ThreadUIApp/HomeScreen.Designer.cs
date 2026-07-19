namespace ThreadUIApp
{
    partial class HomeScreen
    {
        /// <summary>
        /// Required designer variable.
        /// </summary>
        private System.ComponentModel.IContainer components = null;

        /// <summary>
        /// Clean up any resources being used.
        /// </summary>
        /// <param name="disposing">true if managed resources should be disposed; otherwise, false.</param>
        protected override void Dispose(bool disposing)
        {
            if (disposing && (components != null))
            {
                components.Dispose();
            }
            base.Dispose(disposing);
        }

        #region Windows Form Designer generated code

        /// <summary>
        /// Required method for Designer support - do not modify
        /// the contents of this method with the code editor.
        /// </summary>
        private void InitializeComponent()
        {
            System.ComponentModel.ComponentResourceManager resources = new System.ComponentModel.ComponentResourceManager(typeof(HomeScreen));
            panel1 = new Panel();
            transaction_panel = new Panel();
            panel4 = new Panel();
            request_button = new Button();
            withdraw_button = new Button();
            deposit_button = new Button();
            transfere_button = new Button();
            transaction_button = new Button();
            account_management_panel = new Panel();
            panel5 = new Panel();
            button3 = new Button();
            button5 = new Button();
            view_account_button = new Button();
            account_management_button = new Button();
            pictureBox1 = new PictureBox();
            panel1.SuspendLayout();
            transaction_panel.SuspendLayout();
            panel4.SuspendLayout();
            account_management_panel.SuspendLayout();
            panel5.SuspendLayout();
            ((System.ComponentModel.ISupportInitialize)pictureBox1).BeginInit();
            SuspendLayout();
            // 
            // panel1
            // 
            panel1.AutoScroll = true;
            panel1.Controls.Add(transaction_panel);
            panel1.Controls.Add(transaction_button);
            panel1.Controls.Add(account_management_panel);
            panel1.Controls.Add(account_management_button);
            panel1.Controls.Add(pictureBox1);
            panel1.Dock = DockStyle.Left;
            panel1.Location = new Point(0, 0);
            panel1.Name = "panel1";
            panel1.Size = new Size(200, 544);
            panel1.TabIndex = 0;
            // 
            // transaction_panel
            // 
            transaction_panel.Controls.Add(panel4);
            transaction_panel.Dock = DockStyle.Top;
            transaction_panel.Location = new Point(0, 382);
            transaction_panel.Name = "transaction_panel";
            transaction_panel.Size = new Size(200, 153);
            transaction_panel.TabIndex = 5;
            // 
            // panel4
            // 
            panel4.Controls.Add(request_button);
            panel4.Controls.Add(withdraw_button);
            panel4.Controls.Add(deposit_button);
            panel4.Controls.Add(transfere_button);
            panel4.Dock = DockStyle.Right;
            panel4.Font = new Font("Constantia", 10F);
            panel4.Location = new Point(35, 0);
            panel4.Name = "panel4";
            panel4.Size = new Size(165, 153);
            panel4.TabIndex = 0;
            // 
            // request_button
            // 
            request_button.Dock = DockStyle.Top;
            request_button.ImageAlign = ContentAlignment.MiddleLeft;
            request_button.Location = new Point(0, 102);
            request_button.Name = "request_button";
            request_button.Size = new Size(165, 34);
            request_button.TabIndex = 3;
            request_button.Text = "Request";
            request_button.TextAlign = ContentAlignment.MiddleLeft;
            request_button.UseVisualStyleBackColor = true;
            // 
            // withdraw_button
            // 
            withdraw_button.Dock = DockStyle.Top;
            withdraw_button.ImageAlign = ContentAlignment.MiddleLeft;
            withdraw_button.Location = new Point(0, 68);
            withdraw_button.Name = "withdraw_button";
            withdraw_button.Size = new Size(165, 34);
            withdraw_button.TabIndex = 0;
            withdraw_button.Text = "Withdraw";
            withdraw_button.TextAlign = ContentAlignment.MiddleLeft;
            withdraw_button.UseVisualStyleBackColor = true;
            // 
            // deposit_button
            // 
            deposit_button.Dock = DockStyle.Top;
            deposit_button.ImageAlign = ContentAlignment.MiddleLeft;
            deposit_button.Location = new Point(0, 34);
            deposit_button.Name = "deposit_button";
            deposit_button.Size = new Size(165, 34);
            deposit_button.TabIndex = 1;
            deposit_button.Text = "Deposit";
            deposit_button.TextAlign = ContentAlignment.MiddleLeft;
            deposit_button.UseVisualStyleBackColor = true;
            // 
            // transfere_button
            // 
            transfere_button.Dock = DockStyle.Top;
            transfere_button.ImageAlign = ContentAlignment.MiddleLeft;
            transfere_button.Location = new Point(0, 0);
            transfere_button.Name = "transfere_button";
            transfere_button.Size = new Size(165, 34);
            transfere_button.TabIndex = 2;
            transfere_button.Text = "Transfere";
            transfere_button.TextAlign = ContentAlignment.MiddleLeft;
            transfere_button.UseVisualStyleBackColor = true;
            // 
            // transaction_button
            // 
            transaction_button.Dock = DockStyle.Top;
            transaction_button.Font = new Font("Impact", 10F);
            transaction_button.Location = new Point(0, 348);
            transaction_button.Name = "transaction_button";
            transaction_button.Size = new Size(200, 34);
            transaction_button.TabIndex = 4;
            transaction_button.Text = "Transact";
            transaction_button.TextAlign = ContentAlignment.MiddleLeft;
            transaction_button.UseVisualStyleBackColor = true;
            // 
            // account_management_panel
            // 
            account_management_panel.Controls.Add(panel5);
            account_management_panel.Dock = DockStyle.Top;
            account_management_panel.Location = new Point(0, 204);
            account_management_panel.Name = "account_management_panel";
            account_management_panel.Size = new Size(200, 144);
            account_management_panel.TabIndex = 3;
            // 
            // panel5
            // 
            panel5.Controls.Add(button3);
            panel5.Controls.Add(button5);
            panel5.Controls.Add(view_account_button);
            panel5.Dock = DockStyle.Right;
            panel5.Font = new Font("Constantia", 10F, FontStyle.Regular, GraphicsUnit.Point, 0);
            panel5.Location = new Point(35, 0);
            panel5.Name = "panel5";
            panel5.Size = new Size(165, 144);
            panel5.TabIndex = 0;
            // 
            // button3
            // 
            button3.Dock = DockStyle.Top;
            button3.Location = new Point(0, 68);
            button3.Name = "button3";
            button3.Size = new Size(165, 34);
            button3.TabIndex = 0;
            button3.Text = "button4";
            button3.TextAlign = ContentAlignment.MiddleLeft;
            button3.UseVisualStyleBackColor = true;
            // 
            // button5
            // 
            button5.Dock = DockStyle.Top;
            button5.Location = new Point(0, 34);
            button5.Name = "button5";
            button5.Size = new Size(165, 34);
            button5.TabIndex = 2;
            button5.Text = "button5";
            button5.TextAlign = ContentAlignment.MiddleLeft;
            button5.UseVisualStyleBackColor = true;
            // 
            // view_account_button
            // 
            view_account_button.Dock = DockStyle.Top;
            view_account_button.Location = new Point(0, 0);
            view_account_button.Name = "view_account_button";
            view_account_button.Size = new Size(165, 34);
            view_account_button.TabIndex = 1;
            view_account_button.Text = "View Account";
            view_account_button.TextAlign = ContentAlignment.MiddleLeft;
            view_account_button.UseVisualStyleBackColor = true;
            // 
            // account_management_button
            // 
            account_management_button.Dock = DockStyle.Top;
            account_management_button.Font = new Font("Impact", 10F);
            account_management_button.Location = new Point(0, 170);
            account_management_button.Name = "account_management_button";
            account_management_button.Size = new Size(200, 34);
            account_management_button.TabIndex = 2;
            account_management_button.Text = "Manage Account";
            account_management_button.TextAlign = ContentAlignment.MiddleLeft;
            account_management_button.UseVisualStyleBackColor = true;
            // 
            // pictureBox1
            // 
            pictureBox1.Dock = DockStyle.Top;
            pictureBox1.Image = (Image)resources.GetObject("pictureBox1.Image");
            pictureBox1.Location = new Point(0, 0);
            pictureBox1.MaximumSize = new Size(200, 170);
            pictureBox1.MinimumSize = new Size(200, 170);
            pictureBox1.Name = "pictureBox1";
            pictureBox1.Size = new Size(200, 170);
            pictureBox1.SizeMode = PictureBoxSizeMode.StretchImage;
            pictureBox1.TabIndex = 1;
            pictureBox1.TabStop = false;
            // 
            // HomeScreen
            // 
            AutoScaleDimensions = new SizeF(10F, 25F);
            AutoScaleMode = AutoScaleMode.Font;
            BackColor = Color.White;
            ClientSize = new Size(928, 544);
            Controls.Add(panel1);
            Icon = (Icon)resources.GetObject("$this.Icon");
            MinimumSize = new Size(950, 600);
            Name = "HomeScreen";
            StartPosition = FormStartPosition.CenterScreen;
            Text = "Thread";
            panel1.ResumeLayout(false);
            transaction_panel.ResumeLayout(false);
            panel4.ResumeLayout(false);
            account_management_panel.ResumeLayout(false);
            panel5.ResumeLayout(false);
            ((System.ComponentModel.ISupportInitialize)pictureBox1).EndInit();
            ResumeLayout(false);
        }

        #endregion

        private Panel panel1;
        private PictureBox pictureBox1;
        private Panel transaction_panel;
        private Button transaction_button;
        private Panel account_management_panel;
        private Button account_management_button;
        private Button transfere_button;
        private Button deposit_button;
        private Button withdraw_button;
        private Button button5;
        private Button view_account_button;
        private Button button3;
        private Panel panel4;
        private Button request_button;
        private Panel panel5;
    }
}